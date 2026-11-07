// SPDX-License-Identifier: MIT

#ifndef RIN_LIBCXX_NEW_RUNTIME_H
#define RIN_LIBCXX_NEW_RUNTIME_H

#include "../libc/stddef.h"
#include <rin/cpp/coroutine_abi.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef void (*rin_cxx_new_handler_fn)(void);
typedef void (*rin_coro_entry_fn)(void* frame);

rin_cxx_new_handler_fn rin_cxx_get_new_handler(void);
rin_cxx_new_handler_fn rin_cxx_set_new_handler(rin_cxx_new_handler_fn handler);

void* rin_cxx_operator_new(size_t size);
void* rin_cxx_operator_new_nothrow(size_t size);
void* rin_cxx_operator_new_aligned(size_t size, size_t alignment);
void* rin_cxx_operator_new_aligned_nothrow(size_t size, size_t alignment);

/* Coroutine frame control ABI shared by <coroutine> and compiler lowering. */
int rin_coro_frame_init(void* frame, size_t frame_size,
                        size_t promise_offset,
                        rin_coro_entry_fn resume_entry,
                        rin_coro_entry_fn destroy_entry);
int rin_coro_done(void* frame);
void rin_coro_resume(void* frame);
void rin_coro_destroy(void* frame);
void* rin_coro_handle_from_promise(void* promise);
void* rin_coro_handle_promise(void* frame);
void* rin_coro_noop_frame_address(void);
uint64_t rin_coro_frame_state(void* frame);
void rin_coro_frame_set_state(void* frame, uint64_t state);
void rin_coro_frame_mark_done(void* frame);

#ifdef __cplusplus
}
#endif

#endif
