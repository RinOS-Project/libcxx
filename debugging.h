/*
 * RinOS C++26 <debugging>
 * Debugger presence and trap support for freestanding user processes.
 */
#ifndef RINCXX_DEBUGGING_H
#define RINCXX_DEBUGGING_H

#include "rincxx.h"

#if defined(__cplusplus) && __cplusplus > 202002L && \
    (__cplusplus > 202302L || defined(RIN_ENABLE_CXX26_DEBUGGING)) && \
    defined(RIN_FREESTANDING) && defined(RIN_USERSPACE)

#include <errno.h>
#include <sys/ptrace.h>

#ifndef __cpp_lib_debugging
#define __cpp_lib_debugging 202403L
#endif

#if defined(_MSC_VER)
#include <intrin.h>
#endif

namespace std {

inline void breakpoint() noexcept {
#if defined(_MSC_VER)
    __debugbreak();
#elif defined(__clang__) && __has_builtin(__builtin_debugtrap)
    __builtin_debugtrap();
#elif defined(__i386__) || defined(__x86_64__)
    __asm__ volatile("int3" ::: "memory");
#else
    __builtin_trap();
#endif
}

bool is_debugger_present() noexcept;

inline void breakpoint_if_debugging() noexcept {
    if (is_debugger_present()) breakpoint();
}

} // namespace std

#endif /* RinOS C++26 debugging API */
#endif /* RINCXX_DEBUGGING_H */
