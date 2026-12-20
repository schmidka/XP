#include "sys/ThreadPool.h"

#include <memory>

namespace xp::sys {

using StdLock = std::unique_lock<std::mutex>;

ThreadPool& ThreadPool::get() {
  static ThreadPool s_pool;
  return s_pool;
}

ThreadPool::ThreadPool() : m_terminate(false) {
  size_t numThreads = std::thread::hardware_concurrency();
  m_threads.reserve(numThreads);

  for (size_t i = 0; i < numThreads; ++i) {
    m_threads.emplace_back([this] {
      // Each thread continually awaits tasks.
      while (true) {
        std::packaged_task<void()> task;
        {
          StdLock lock(this->m_mutex);

          auto waitFor = [this] {
            return this->m_terminate || !this->m_pending.empty();
          };
          this->m_condition.wait(lock, waitFor);

          // Terminate thread if pool is terminated
          if (this->m_terminate) {
            return;
          }

          // Pool is not terminated, so there is a new task for this thread
          task = std::move(this->m_pending.front());
          this->m_pending.pop();
        }

        task();
      }
    });
  }
}
std::future<void> ThreadPool::enqueue(std::function<void()> f) {
  if (m_terminate) {
    return std::future<void>();
  }

  // Package the function, construct a future
  auto task   = std::packaged_task<void()>(std::move(f));
  auto future = task.get_future();
  {
    StdLock lock(m_mutex);
    m_pending.push(std::move(task));
  }
  m_condition.notify_one();
  return future;
}


ThreadPool::~ThreadPool() {
  m_terminate.store(true);

  // Remove all pending tasks
  {
    StdLock lock(m_mutex);
    while (!m_pending.empty()) {
      m_pending.pop();
    }
  }

  // Wake threads and wait for all of them
  m_condition.notify_all();
  for (auto& thread : m_threads) {
    thread.join();
  }
}

}  // namespace xp::sys
