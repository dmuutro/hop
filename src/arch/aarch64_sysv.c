#include "arch.h"
#include <string.h>

extern void hop_arch_ctx_trampoline(void);

void hop_arch_ctx_init(HopArchCtx *ctx, void *stack_top, HopArchEntryFn fn, HopTaskId id, HopScheduler *sched) {
    memset(ctx, 0, sizeof(*ctx));

    uintptr_t sp = (uintptr_t)stack_top & ~(uintptr_t)15;

    ctx->sp = sp;
    ctx->lr = (uint64_t)(uintptr_t)hop_arch_ctx_trampoline;
    ctx->x19 = (uint64_t)(uintptr_t)fn;
    ctx->x20 = (uint64_t)(int64_t)id;
    ctx->x21 = (uint64_t)(uintptr_t)sched;
}
