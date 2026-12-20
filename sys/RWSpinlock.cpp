#include "sys/RWSpinlock.h"

#include "sys/Spinlock.h"

namespace xp::sys {

RWSpinlock::RWSpinlock() : m_numReaders(0), m_isWriteLocked(false) {
  m_lock.clear();
}

void RWSpinlock::lock() {
  Backoff backoff;

  // Await the write lock
  while (m_lock.test_and_set(std::memory_order_acquire)) {
    backoff();
  }

  // Flag that we are writing
  m_isWriteLocked.store(true);

  // Wait for the read queue to clear
  backoff.clear();
  while (m_numReaders.load(std::memory_order_acquire) > 0) {
    backoff();
  }
}

bool RWSpinlock::tryLock() {
  // Make a single attempt to acquire the write lock.
  if (m_lock.test_and_set(std::memory_order_acquire)) {
    return false;
  }

  // Flag that we are writing
  m_isWriteLocked.store(true);

  // If any readers have a lock then the try failed. Release the previously
  // acquired resources.
  if (m_numReaders.load(std::memory_order_acquire) > 0) {
    m_isWriteLocked.store(false);
    m_lock.clear();
    return false;
  }

  // All operations succeeded, continue
  return true;
}

void RWSpinlock::unlock() {
  // Notify that we are not writing and release the lock
  m_isWriteLocked.store(false, std::memory_order_release);
  m_lock.clear(std::memory_order_release);
}

bool RWSpinlock::tryReadLock() {
  // Speculatively try to list yourself as a reader. If this fails, immediately
  // remove yourself from the list.
  m_numReaders.fetch_add(1, std::memory_order_release);
  if (m_isWriteLocked.load(std::memory_order_acquire)) {
    readUnlock();
    return false;
  }

  return true;
}

void RWSpinlock::readLock() {
  Backoff backoff;
  while (!tryReadLock()) {
    backoff();
  }
}

void RWSpinlock::readUnlock() {
  m_numReaders.fetch_sub(1, std::memory_order_release);
}


}  // namespace xp::sys
