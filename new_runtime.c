// SPDX-License-Identifier: MIT

#include "new_runtime.h"
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

extern void* rin_malloc(size_t size);
extern void* rin_aligned_alloc(size_t size, size_t alignment);
extern void rin_log(const char* message);
extern void rin_exit(int status) __attribute__((noreturn));

#ifdef __cplusplus
}
#endif

static rin_cxx_new_handler_fn rin_cxx_new_handler_state;

typedef RinCxxCoroutineFrameHeader RinCoroFrameHeader;

_Static_assert(sizeof(RinCoroFrameHeader) == RIN_CXX_CORO_FRAME_HEADER_SIZE,
               "coroutine frame header ABI size mismatch");

static _Alignas(RIN_CXX_CORO_FRAME_ALIGNMENT)
RinCoroFrameHeader rin_coro_noop_frame = {
    .magic = RIN_CXX_CORO_FRAME_MAGIC,
    .frame_size = RIN_CXX_CORO_FRAME_HEADER_SIZE,
    .promise_offset = RIN_CXX_CORO_FRAME_HEADER_SIZE,
    .flags = RIN_CXX_CORO_FRAME_NOOP
};

static RinCoroFrameHeader* rin_coro_header(void* frame) {
    RinCoroFrameHeader* header = (RinCoroFrameHeader*)frame;
    if (!frame || (uintptr_t)frame % RIN_CXX_CORO_FRAME_ALIGNMENT != 0u ||
        header->magic != RIN_CXX_CORO_FRAME_MAGIC) {
        return (void*)0;
    }
    if (header->flags & RIN_CXX_CORO_FRAME_NOOP) {
        return frame == &rin_coro_noop_frame &&
                       header->frame_size ==
                           RIN_CXX_CORO_FRAME_HEADER_SIZE &&
                       header->promise_offset ==
                           RIN_CXX_CORO_FRAME_HEADER_SIZE &&
                       header->state == 0u &&
                       header->resume_entry == 0u &&
                       header->destroy_entry == 0u &&
                       header->flags == RIN_CXX_CORO_FRAME_NOOP
            ? header : (void*)0;
    }
    if (header->frame_size > SIZE_MAX ||
        header->promise_offset > SIZE_MAX ||
        header->frame_size < RIN_CXX_CORO_FRAME_HEADER_SIZE + 1u ||
        header->frame_size % RIN_CXX_CORO_FRAME_ALIGNMENT != 0u ||
        header->promise_offset <
            RIN_CXX_CORO_FRAME_HEADER_SIZE + sizeof(void*) ||
        header->promise_offset >= header->frame_size ||
        header->promise_offset % _Alignof(void*) != 0u ||
        header->resume_entry == 0u || header->destroy_entry == 0u) {
        return (void*)0;
    }
    return header;
}

static uint64_t rin_coro_entry_address(rin_coro_entry_fn entry) {
    return (uint64_t)(uintptr_t)entry;
}

static rin_coro_entry_fn rin_coro_entry_from_address(uint64_t address) {
    return (rin_coro_entry_fn)(uintptr_t)address;
}

static int rin_cxx_valid_alignment(size_t alignment) {
    return alignment >= sizeof(void*) &&
           (alignment & (alignment - 1u)) == 0u;
}

rin_cxx_new_handler_fn rin_cxx_get_new_handler(void) {
    return __atomic_load_n(&rin_cxx_new_handler_state, __ATOMIC_SEQ_CST);
}

rin_cxx_new_handler_fn rin_cxx_set_new_handler(rin_cxx_new_handler_fn handler) {
    return __atomic_exchange_n(&rin_cxx_new_handler_state, handler,
                               __ATOMIC_SEQ_CST);
}

static void* rin_cxx_allocate(size_t size, size_t alignment,
                              int aligned, int nothrow) {
    if (size == 0u) size = 1u;

    /* An invalid align_val_t must not reach the platform allocator.  Apart
     * from avoiding provider-specific behavior, this keeps the nothrow
     * overload failure-atomic (no callback or handler is invoked). */
    if (aligned && !rin_cxx_valid_alignment(alignment)) {
        if (nothrow) return (void*)0;
        rin_log("[NEW] Invalid alignment\n");
        rin_exit(1);
        __builtin_trap();
    }

    for (;;) {
        void* allocation = aligned
            ? rin_aligned_alloc(size, alignment)
            : rin_malloc(size);
        rin_cxx_new_handler_fn handler;

        if (allocation) return allocation;

        handler = rin_cxx_get_new_handler();
        if (handler) {
            handler();
            continue;
        }
        if (nothrow) return (void*)0;

        rin_log("[NEW] Out of memory\n");
        rin_exit(1);
        __builtin_trap();
    }
}

void* rin_cxx_operator_new(size_t size) {
    return rin_cxx_allocate(size, 0u, 0, 0);
}

void* rin_cxx_operator_new_nothrow(size_t size) {
    return rin_cxx_allocate(size, 0u, 0, 1);
}

void* rin_cxx_operator_new_aligned(size_t size, size_t alignment) {
    return rin_cxx_allocate(size, alignment, 1, 0);
}

void* rin_cxx_operator_new_aligned_nothrow(size_t size, size_t alignment) {
    return rin_cxx_allocate(size, alignment, 1, 1);
}

int rin_coro_frame_init(void* frame, size_t frame_size,
                        size_t promise_offset,
                        rin_coro_entry_fn resume_entry,
                        rin_coro_entry_fn destroy_entry) {
    RinCoroFrameHeader* header = (RinCoroFrameHeader*)frame;
    void* frame_address = frame;
    if (!header ||
        (uintptr_t)frame % RIN_CXX_CORO_FRAME_ALIGNMENT != 0u ||
        frame_size < RIN_CXX_CORO_FRAME_HEADER_SIZE + 1u ||
        frame_size % RIN_CXX_CORO_FRAME_ALIGNMENT != 0u ||
        promise_offset <
            RIN_CXX_CORO_FRAME_HEADER_SIZE + sizeof(frame_address) ||
        promise_offset % _Alignof(void*) != 0u ||
        promise_offset >= frame_size ||
        !resume_entry || !destroy_entry) {
        return 0;
    }
    header->magic = RIN_CXX_CORO_FRAME_MAGIC;
    header->frame_size = frame_size;
    header->promise_offset = promise_offset;
    header->state = 0u;
    header->resume_entry = rin_coro_entry_address(resume_entry);
    header->destroy_entry = rin_coro_entry_address(destroy_entry);
    header->flags = 0u;
    header->reserved = 0u;
    for (size_t index = 0u; index < sizeof(frame_address); ++index) {
        ((unsigned char*)frame)[promise_offset - sizeof(frame_address) +
                                index] =
            ((const unsigned char*)&frame_address)[index];
    }
    return 1;
}

int rin_coro_done(void* frame) {
    RinCoroFrameHeader* header = rin_coro_header(frame);
    return !header || (header->flags & RIN_CXX_CORO_FRAME_DONE) != 0u;
}

void rin_coro_resume(void* frame) {
    RinCoroFrameHeader* header = rin_coro_header(frame);
    if (header && !(header->flags & (RIN_CXX_CORO_FRAME_DONE |
                                    RIN_CXX_CORO_FRAME_NOOP)) &&
        header->resume_entry) {
        rin_coro_entry_from_address(header->resume_entry)(frame);
    }
}

void rin_coro_destroy(void* frame) {
    RinCoroFrameHeader* header = rin_coro_header(frame);
    if (header && !(header->flags & RIN_CXX_CORO_FRAME_NOOP) &&
        header->destroy_entry) {
        rin_coro_entry_from_address(header->destroy_entry)(frame);
    }
}

void* rin_coro_handle_from_promise(void* promise) {
    void* frame = (void*)0;
    RinCoroFrameHeader* header;
    const unsigned char* frame_slot;
    if (!promise) return (void*)0;
    frame_slot = (const unsigned char*)promise - sizeof(frame);
    for (size_t index = 0u; index < sizeof(frame); ++index) {
        ((unsigned char*)&frame)[index] =
            frame_slot[index];
    }
    header = rin_coro_header(frame);
    if (!header || (size_t)((unsigned char*)promise -
                            (unsigned char*)frame) !=
                       header->promise_offset) {
        return (void*)0;
    }
    return frame;
}

void* rin_coro_handle_promise(void* frame) {
    RinCoroFrameHeader* header = rin_coro_header(frame);
    if (!header || header->promise_offset >= header->frame_size) {
        return (void*)0;
    }
    return (unsigned char*)frame + header->promise_offset;
}

void* rin_coro_noop_frame_address(void) {
    return &rin_coro_noop_frame;
}

uint64_t rin_coro_frame_state(void* frame) {
    RinCoroFrameHeader* header = rin_coro_header(frame);
    return header ? header->state : 0u;
}

void rin_coro_frame_set_state(void* frame, uint64_t state) {
    RinCoroFrameHeader* header = rin_coro_header(frame);
    if (header && !(header->flags & RIN_CXX_CORO_FRAME_DONE) &&
        !(header->flags & RIN_CXX_CORO_FRAME_NOOP)) {
        header->state = state;
    }
}

void rin_coro_frame_mark_done(void* frame) {
    RinCoroFrameHeader* header = rin_coro_header(frame);
    if (header && !(header->flags & RIN_CXX_CORO_FRAME_NOOP)) {
        header->flags |= RIN_CXX_CORO_FRAME_DONE;
    }
}
