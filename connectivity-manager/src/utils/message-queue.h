/*
Copyright (c) 2013 Vic Hargrave

Licensed under the Apache License, Version 2.0 (the "License");
you may not use this file except in compliance with the License.
You may obtain a copy of the License at

   http://www.apache.org/licenses/LICENSE-2.0

Unless required by applicable law or agreed to in writing, software
distributed under the License is distributed on an "AS IS" BASIS,
WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
See the License for the specific language governing permissions and
limitations under the License.
*/

#ifndef CONNECTIVITY_MANAGER_MESSAGE_QUEUE_H_
#define CONNECTIVITY_MANAGER_MESSAGE_QUEUE_H_

#include <condition_variable>
#include <mutex>
#include <queue>
#include <string>
#include <vector>


template <typename T>
class MessageQueue {
  std::queue<T> m_queue;
  std::mutex m_mutex;
  std::condition_variable m_condv;

 public:
  void add(T item) {
    std::unique_lock<std::mutex> lock(m_mutex);
    m_queue.push(item);
    m_condv.notify_one();
  }
  T remove() {
    std::unique_lock<std::mutex> lock(m_mutex);
    while (m_queue.empty()) {
      m_condv.wait(lock);
    }
    T item = m_queue.front();
    m_queue.pop();
    return item;
  }
  int size() {
    std::unique_lock<std::mutex> lock(m_mutex);
    int size = m_queue.size();
    return size;
  }
};

#endif  // CONNECTIVITY_MANAGER_MESSAGE_QUEUE_H_