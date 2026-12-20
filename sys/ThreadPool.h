#pragma once

#include <condition_variable>
#include <functional>
#include <future>
#include <mutex>
#include <queue>
#include <thread>
#include <vector>

#include "core/XP.h"

namespace xp::sys {

/////////////////////////
// ThreadPool
//
// A ThreadPool to which generic work units may be submitted. A work unit is any
// "void()" type function.
class ThreadPool final {
public:
  // Singleton instance
  static ThreadPool& get();

  // Enqueue a task on the thread pool
  std::future<void> enqueue(std::function<void()> f);

  size_t approxNumPendingTasks() const { return m_pending.size(); }

  size_t numThreads() const { return m_threads.size(); }

  void terminateThreads() { m_terminate.store(true); };

private:
  ThreadPool();

  ~ThreadPool();

  XP_NO_COPY(ThreadPool)
  XP_NO_MOVE(ThreadPool)

  std::queue<std::packaged_task<void()>> m_pending;
  std::vector<std::thread>               m_threads;

  mutable std::mutex              m_mutex;
  mutable std::condition_variable m_condition;

  std::atomic<bool> m_terminate;
};

}  // namespace xp::sys
