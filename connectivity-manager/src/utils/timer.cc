/*
Copyright (c) 2019, The Linux Foundation. All rights reserved.

Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions are
met:
    * Redistributions of source code must retain the above copyright
      notice, this list of conditions and the following disclaimer.
    * Redistributions in binary form must reproduce the above
      copyright notice, this list of conditions and the following
      disclaimer in the documentation and/or other materials provided
      with the distribution.
    * Neither the name of The Linux Foundation nor the names of its
      contributors may be used to endorse or promote products derived
      from this software without specific prior written permission.

THIS SOFTWARE IS PROVIDED "AS IS" AND ANY EXPRESS OR IMPLIED
WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF
MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NON-INFRINGEMENT
ARE DISCLAIMED.  IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS
BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR
BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE
OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN
IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
*/
#include "timer.h"

#include <cassert>

Timer::~Timer() {
    close();
}

void Timer::init(std::unique_lock<std::mutex> *lock) {
    if (state_ == kUninitialized) {
        state_ = kInitializing;
        // Caller must hold tasks_lock_
        thread_ = std::thread{[this]() { threadFunction(); }};
    }

    // Block until after the thread has taken the weak_ptr (to ensure the timer
    // won't be deleted before the thread could take it)
    timer_condvar_.wait(*lock, [this]() -> bool { return state_ != kInitializing; });
}

std::shared_ptr<Timer> Timer::create() {
    return std::make_shared<Timer>(Passkey<Timer>());
}

void Timer::close() {
    {
        std::lock_guard<std::mutex> lock{timer_lock_};
        state_ = kClosed;
    }
    timer_condvar_.notify_all();

    if (thread_.joinable()) {
        if (std::this_thread::get_id() != thread_.get_id()) {
            thread_.join();
        } else {
            thread_.detach();
        }
    }
}

void Timer::threadFunction() {
    // In case the thread self-destructed, we can't access the member variables.
    // So we'll use the weak_ptr to check if we are supposed to keep running or not
    std::weak_ptr<Timer> weak_self_ = shared_from_this();

    // We got the weak_ptr, we can release init()
    {
        std::lock_guard<std::mutex> lock{timer_lock_};
        state_ = kInitialized;
    }
    timer_condvar_.notify_all();

    for (;;) {
        std::shared_ptr<Timer> timer = weak_self_.lock();
        if (!timer) {
            // The timer self-deleted, exit the thread
            return;
        }
        // From now on, we can access "this", the shared_ptr ensures it won't
        // get deleted until the next iteration

        std::unique_lock<std::mutex> lock{timer_lock_};
        if (state_ != kInitialized) {
            // Timer is closing, exit
            return;
        }
        if (tasks_.empty()) {
            timer_condvar_.wait(lock);
        } else {
            timer_condvar_.wait_until(lock, tasks_.begin()->first);
        }

        if (state_ != kInitialized) {
            // Timer is closing, exit
            return;
        }
        if (tasks_.empty()) {
            // No more tasks
            continue;
        }

        time_point run_time = tasks_.begin()->first;
        auto now_ = clock::now();
        if (run_time > now_) {
            // Next task hasn't expire yet
            continue;
        }

        auto task = tasks_.begin()->second.lock();
        tasks_.erase(tasks_.begin());

        if (!task) {
            // task was deleted
            continue;
        }
        if (!task->enabled_) {
            // Task was cancelled
            continue;
        }
        assert(run_time == task->next_run_);

        active_task_ = task;

        // Task is not periodic, disable it.
        // Do it now to avoid a race where another thread thinks the task
        // _will_ run while it already _has_ and is about to disable itself.
        // There could be an issue in the other direction (the thread believes
        // the task _won't_ run but it actually will shortly) but that's should
        // be easier to deal with.
        if (task->period_ == duration{}) {
            task->enabled_ = false;
        }

        // Release the lock while running the task
        lock.unlock();
        task->task_function_();
        lock.lock();

        // Done with the task, notify any thread waiting for it to finish
        active_task_.reset();
        timer_condvar_.notify_all();

        if (!task->enabled_) {
            // Task was cancelled
        } else if (task->next_run_ != run_time) {
            // Task has already been rescheduled, nothing to do
        } else {
            // Scheduling next run, skipping missed periods. There could be lot
            // of periods to skip (e.g. after waking from stand-by) so we can't
            // just do a increment+loop.
            auto period_count = (clock::now() - task->next_run_) / task->period_;
            task->next_run_ += (period_count + 1) * task->period_;
            tasks_.emplace(task->next_run_, task);
        }
    }
}

std::shared_ptr<Timer::Task> Timer::createTask(std::function<void(void)> func) {
    auto task = std::make_shared<Task>();
    task->timer_ = shared_from_this();
    task->task_function_ = std::move(func);
    return task;
}

std::shared_ptr<Timer::Task> Timer::createTask(std::function<void(void)> func, duration delay, duration period) {
    auto task = createTask(std::move(func));
    update(task, delay, period);
    return task;
}

void Timer::update(const std::shared_ptr<Task> &task, duration delay, duration period) {
    update(task, clock::now() + delay, delay, period);
}

void Timer::update(const std::shared_ptr<Task> &task, time_point time, duration period) {
    update(task, time, {}, period);
}

void Timer::update(const std::shared_ptr<Task> &task, time_point time, duration delay, duration period) {
    bool next_to_run;
    {
        std::unique_lock<std::mutex> lock{timer_lock_};
        switch (state_) {
            case kUninitialized:
            case kInitializing:
                init(&lock);
                if (state_ != kInitialized) {
                    return;
                }
                break;
            case kInitialized:
                break;
            case kClosed:
                return;
        }

        if (task->enabled_ && (task->next_run_ != time)) {
            // Delete old schedule
            removeOldSchedule(task);
        }

        task->enabled_ = true;
        task->delay_ = delay;
        task->period_ = period;
        task->next_run_ = time;

        tasks_.emplace(task->next_run_, task);

        // Check if this task is the next one to run
        next_to_run = (tasks_.begin()->first == task->next_run_);
    }

    if (next_to_run) {
        // Wake the thread so it can update its sleep period
        timer_condvar_.notify_all();
    }
}

bool Timer::cancel(const std::shared_ptr<Task> &task, bool wait) {
    std::unique_lock<std::mutex> lock{timer_lock_};
    task->enabled_ = false;
    removeOldSchedule(task);

    return (!wait) || waitTask(&lock, task);
}

bool Timer::waitTask(std::unique_lock<std::mutex> *lock, const std::shared_ptr<Task> &task) {
    if (std::this_thread::get_id() == thread_.get_id()) {
        // The task is cancelling itself, we would deadlock
        return false;
    }

    timer_condvar_.wait(*lock, [this, task]() -> bool { return (active_task_ != task); });
    return true;
}

void Timer::removeOldSchedule(const std::shared_ptr<Task> &task) {
    // Caller must hold timer_lock_

    auto range = tasks_.equal_range(task->next_run_);
    while (range.first != range.second) {
        // There could be multiple tasks with the same schedule, so we need
        // to check if we have the correct one (note: C++ can't directly compare
        // a weak_ptr with a shared_ptr)
        if (range.first->second.owner_before(task) || task.owner_before(range.first->second)) {
            ++range.first;
        } else {
            tasks_.erase(range.first);
            break;
        }
    }
}
