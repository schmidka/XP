#pragma once

#include <atomic>


namespace xp::sys {

///////////////////
//   Backoff
// 
// Exponential backoff. Calls pause 1, 2, 4 and 8 times before yielding.
class Backoff {
public:
  Backoff() { clear(); }
  void clear() { m_numPauseAttempts = 1; }

  void operator()();

private:
  int m_numPauseAttempts;
};

///////////////////
// Spinlock
//
// A basic spinlock using simple std atomics. Uses an exponential backoff when
// busy-waiting, eventually yielding if contention persists.
class Spinlock {
public:
  // Attempt to acquire the lock. Returns true if successful, else false.
  bool tryLock() { return !m_lock.test_and_set(std::memory_order_acquire); }

  // Acquire the lock. Blocks until lock is acquired.
  void lock();
  void operator()() { lock(); }

  // Release the lock
  void unlock() { m_lock.clear(std::memory_order_release); }

private:
  std::atomic_flag m_lock = ATOMIC_FLAG_INIT;
};

}  // namespace xp::sys
