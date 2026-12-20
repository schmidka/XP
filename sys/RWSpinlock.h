#pragma once

#include <atomic>

namespace xp::sys {


///////////////////
// RWSpinlock
//
// A single writer, multiple reader lock. Uses std atomics.
class RWSpinlock {
public:
  RWSpinlock();

  // Acquire the write lock
  void lock();
  void operator()() { lock(); }

  // Try to acquire the write lock. Return true if lock was acquired
  bool tryLock();

  // Release the write lock.
  void unlock();

  // Acquire a read lock
  void readLock();

  // Try to acquire a read lock. Return true if lock was acquired
  bool tryReadLock();

  // Release the read lock.
  void readUnlock();

private:
  std::atomic<int64_t> m_numReaders;
  std::atomic<bool>    m_isWriteLocked;
  std::atomic_flag     m_lock;
};

// RAII write lock
class ScopeWriteLock {
public:
  ScopeWriteLock(RWSpinlock& lock) : m_lock(lock) { m_lock.lock(); }
  ~ScopeWriteLock() { m_lock.unlock(); }

private:
  RWSpinlock& m_lock;
};

// RAII read lock
class ScopeReadLock {
public:
  ScopeReadLock(RWSpinlock& lock) : m_lock(lock) { m_lock.readLock(); }
  ~ScopeReadLock() { m_lock.readUnlock(); }

private:
  RWSpinlock& m_lock;
};

}  // namespace xp::sys
