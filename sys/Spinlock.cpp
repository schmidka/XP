#include "sys/Spinlock.h"

#include <xmmintrin.h>

#include <atomic>
#if WIN32 // I like windows, but windows.h remains evil
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <sched.h>
#endif

namespace xp::sys {

void Backoff::operator()() {
  if (m_numPauseAttempts < 8) {
    for (int i = 0; i < m_numPauseAttempts; ++i) {
      _mm_pause();
    }
    m_numPauseAttempts *= 2;
  } else {
#if WIN32 
    SwitchToThread();
#else  // POSIX
    sched_yield();
#endif
  }
}

void Spinlock::lock() {
  Backoff backoff;
  while (!tryLock()) {
    backoff();
  }
}

}  // namespace xp::sys
