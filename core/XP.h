#pragma once
// Common functionality for the xp vulkan library. Keep brief.

#include <cassert>
#include <cstdio>
#include <cstdlib>

#ifdef POSIX
// For debug break
#include <signal.h>
#endif

// Unused parameter
#define XP_UNUSED(x) (void)(x)

// Asserts.
#define XP_ASSERT assert
#define XP_STATIC_ASSERT static_assert

// Print a fatal error and abort, in all build configurations.
#define XP_FATAL(fmt, ...)                                            \
  do {                                                                \
    std::fprintf(stderr, "[xp] fatal: " fmt "\n", ##__VA_ARGS__);     \
    std::abort();                                                     \
  } while (0)

// Debug break
#ifdef _MSC_VER
#define XP_DEBUG_BREAK() __debugbreak()
#else
#define XP_DEBUG_BREAK() raise(SIGTRAP)
#endif

// Mark class as not copyable
#define XP_NO_COPY(x)              \
  x(const x&)            = delete; \
  x& operator=(const x&) = delete;

// Mark class as using default copy construct/assign
#define XP_DEFAULT_COPY(x)          \
  x(const x&)            = default; \
  x& operator=(const x&) = default;

// Mark class as using custom copy construct/assign
#define XP_CUSTOM_COPY(x) \
  x(const x&);            \
  x& operator=(const x&);

// Mark class as not movable
#define XP_NO_MOVE(x)         \
  x(x&&)            = delete; \
  x& operator=(x&&) = delete;

// Mark class as using default move construct/assign
#define XP_DEFAULT_MOVE(x)     \
  x(x&&)            = default; \
  x& operator=(x&&) = default;

// Mark class as using custom move construct/assign
#define XP_CUSTOM_MOVE(x) \
  x(x&&);                 \
  x& operator=(x&&);
