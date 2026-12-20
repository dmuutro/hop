#ifndef HOP_ARCH_H
#define HOP_ARCH_H

#include "hop.h"

#include <stdint.h>

typedef struct HopArchCtx HopArchCtx;


#if (defined(__aarch64__) || defined(__arm64__)) && (defined(__unix__) || defined(__APPLE__))

struct HopArchCtx {
    uint64_t sp; // stack pointer
    uint64_t x19, x20, x21, x22, x23, x24, x25, x26, x27, x28; // general-purpose registers
    uint64_t fp; // frame pointer
    uint64_t lr; // link register
    uint64_t d8, d9, d10, d11, d12, d13, d14, d15; // floating-point/SIMD registers
};

#else
#error "Unsupported architecture/ABI (currently ARM64 SysV/Apple Silicon only)"
#endif

typedef void (*HopArchEntryFn)(HopTaskId task_id, HopScheduler *sched);

void hop_arch_ctx_init(HopArchCtx *ctx, void *stack_top, HopArchEntryFn fn, HopTaskId id, HopScheduler *sched);
void hop_arch_ctx_swap(HopArchCtx *from, const HopArchCtx *to);

#endif // HOP_ARCH_H
