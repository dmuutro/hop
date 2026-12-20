#include "test.h"

static void detached_task_freed_when_it_finishes(HopCtx *ctx) {
    HopTaskId d = hop_ctx_spawn(ctx, task_return_arg, V(1));
    hop_detach(ctx, d);
    hop_yield(ctx);
    HopTaskId next = hop_ctx_spawn(ctx, task_return_arg, V(2));
    CHECK(next == d);
    hop_join(ctx, next);
}

static void detach_after_finish_frees_now(HopCtx *ctx) {
    HopTaskId d = hop_ctx_spawn(ctx, task_return_arg, V(1));
    hop_yield(ctx);
    hop_detach(ctx, d);
    HopTaskId next = hop_ctx_spawn(ctx, task_return_arg, V(2));
    CHECK(next == d);
    hop_join(ctx, next);
}

static void join_after_detach_gets_result(HopCtx *ctx) {
    HopTaskId t = hop_ctx_spawn(ctx, task_yield_then_return_arg, V(3));
    hop_detach(ctx, t);
    CHECK(I(hop_join(ctx, t)) == 3);
}

static HopTaskId detach_target;

static void *detacher(HopCtx *ctx, void *arg) {
    (void)arg;
    hop_detach(ctx, detach_target);
    return NULL;
}

static void detach_while_joining_is_ignored(HopCtx *ctx) {
    detach_target = hop_ctx_spawn(ctx, task_yield_then_return_arg, V(4));
    HopTaskId d = hop_ctx_spawn(ctx, detacher, NULL);
    CHECK(I(hop_join(ctx, detach_target)) == 4);
    hop_join(ctx, d);
}

static void detach_on_free_slot_does_nothing(HopCtx *ctx) {
    HopTaskId t = hop_ctx_spawn(ctx, task_return_arg, V(5));
    hop_join(ctx, t);
    hop_detach(ctx, t);

    HopTaskId u = hop_ctx_spawn(ctx, task_yield_then_return_arg, V(6));
    CHECK(u == t);
    CHECK(I(hop_join(ctx, u)) == 6);
}

static void reused_detached_slot_is_joinable(HopCtx *ctx) {
    HopTaskId d = hop_ctx_spawn(ctx, task_return_arg, V(7));
    hop_detach(ctx, d);
    hop_yield(ctx);

    HopTaskId j = hop_ctx_spawn(ctx, task_yield_then_return_arg, V(9));
    CHECK(j == d);
    for (int i = 0; i < 3; ++i) hop_yield(ctx);

    HopTaskId k = hop_ctx_spawn(ctx, task_return_arg, V(11));
    CHECK(k != j);
    CHECK(I(hop_join(ctx, j)) == 9);
    hop_join(ctx, k);
}

int main(void) {
    RUN(detached_task_freed_when_it_finishes);
    RUN(detach_after_finish_frees_now);
    RUN(join_after_detach_gets_result);
    RUN(detach_while_joining_is_ignored);
    RUN(detach_on_free_slot_does_nothing);
    RUN(reused_detached_slot_is_joinable);
    return TEST_RESULT();
}
