/* SPDX-License-Identifier: MIT */
#include "debugging.h"

#if defined(__cplusplus) && __cplusplus > 202002L && \
    (__cplusplus > 202302L || defined(RIN_ENABLE_CXX26_DEBUGGING)) && \
    defined(RIN_FREESTANDING) && defined(RIN_USERSPACE)

namespace std {

#if defined(__GNUC__) || defined(__clang__)
__attribute__((weak))
#endif
bool is_debugger_present() noexcept {
    const int saved_errno = errno;
    const long result = ::ptrace(PTRACE_IS_TRACED_SELF, 0, nullptr, nullptr);
    errno = saved_errno;
    return result > 0;
}

} // namespace std

#endif
