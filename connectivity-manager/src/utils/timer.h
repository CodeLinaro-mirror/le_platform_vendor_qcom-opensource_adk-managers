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
#ifndef SRC_UTILS_TIMER_H_
#define SRC_UTILS_TIMER_H_

#include <chrono>
#include <condition_variable>
#include <map>
#include <memory>
#include <mutex>
#include <thread>
#include <functional>

#include "passkey.h"

class Timer : public std::enable_shared_from_this<Timer> {
 public:
    using clock = std::chrono::steady_clock;
    using time_point = clock::time_point;
    using duration = clock::duration;

    class Task : public std::enable_shared_from_this<Task> {
        friend Timer;

     public:
        std::shared_ptr<Timer> getTimer() const { return timer_; }
        bool isEnabled() const { return enabled_; }
        duration getDelay() const { return delay_; }
        duration getPeriod() const { return period_; }
        time_point nextRun() const {
            // next_run_ can be changed by the timer itself, so we need to lock
            std::lock_guard<std::mutex> l{timer_->timer_lock_};
            return next_run_;
        }

        void update(duration delay, duration period = {}) { timer_->update(shared_from_this(), delay, period); }
        void update(time_point time, duration period = {}) { timer_->update(shared_from_this(), time, period); }
        bool cancel(bool wait = true) { return timer_->cancel(shared_from_this(), wait); }

     private:
        std::shared_ptr<Timer> timer_;
        bool enabled_{false};
        duration delay_{};
        duration period_{};
        time_point next_run_{};
        std::function<void(void)> task_function_;
    };

 public:
    // Timer must be a shared_ptr, so use a passkey to force the user of create()
    explicit Timer(Passkey<Timer> /*notused*/) {}
    ~Timer();

    Timer(const Timer &) = delete;
    Timer &operator=(const Timer &) = delete;

    static std::shared_ptr<Timer> create();
    void close();

    std::shared_ptr<Task> createTask(std::function<void(void)> func);
    std::shared_ptr<Task> createTask(std::function<void(void)> func, duration delay, duration period = {});
    void update(const std::shared_ptr<Task> &task, duration delay, duration period = {});
    void update(const std::shared_ptr<Task> &task, time_point time, duration period = {});
    bool cancel(const std::shared_ptr<Task> &task, bool wait = true);

 private:
    void init(std::unique_lock<std::mutex> *lock);
    void threadFunction();

    bool waitTask(std::unique_lock<std::mutex> *lock, const std::shared_ptr<Task> &task);

    void update(const std::shared_ptr<Task> &task, time_point time, duration delay, duration period);

    void removeOldSchedule(const std::shared_ptr<Task> &task);

 private:
    enum {
        kUninitialized,
        kInitializing,
        kInitialized,
        kClosed
    } state_{kUninitialized};

    std::thread thread_;

    std::mutex timer_lock_;
    std::condition_variable timer_condvar_;

    std::multimap<time_point, std::weak_ptr<Task>> tasks_;

    std::shared_ptr<Task> active_task_;  ///< Current running task. Used when waiting for a task to finish.
};

#endif  // SRC_UTILS_TIMER_H_
