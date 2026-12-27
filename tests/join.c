#include "test.h"

static void join_returns_result(HopCtx *ctx) {
    HopTaskId t = hop_ctx_spawn(ctx, task_yield_then_return_arg, V(42));
    CHECK(t >= 0);
    CHECK(I(hop_join(ctx, t)) == 42);
}

static void join_after_task_finished(HopCtx *ctx) {
    HopTaskId t = hop_ctx_spawn(ctx, task_return_arg, V(7));
    hop_yield(ctx);
    CHECK(I(hop_join(ctx, t)) == 7);
}

static void self_join_returns_null(HopCtx *ctx) {
    HopTaskId t = hop_ctx_spawn(ctx, task_return_arg, V(1));
    hop_join(ctx, t);  // root is task 0 in a fresh scheduler
    CHECK(hop_join(ctx, 0) == NULL);
}

static void double_join_returns_null(HopCtx *ctx) {
    HopTaskId t = hop_ctx_spawn(ctx, task_return_arg, V(5));
    CHECK(I(hop_join(ctx, t)) == 5);
    CHECK(hop_join(ctx, t) == NULL);
}

static void join_invalid_id_returns_null(HopCtx *ctx) {
    CHECK(hop_join(ctx, HOP_INVALID_TASK_ID) == NULL);
    CHECK(hop_join(ctx, 12345) == NULL);
}

static HopTaskId second_joiner_target;
static intptr_t second_joiner_first_result;

static void *first_joiner(HopCtx *ctx, void *arg) {
    (void)arg;
    second_joiner_first_result = I(hop_join(ctx, second_joiner_target));
    return NULL;
}

static void second_joiner_returns_null(HopCtx *ctx) {
    second_joiner_target = hop_ctx_spawn(ctx, task_yield_then_return_arg, V(9));
    second_joiner_first_result = 0;
    HopTaskId a = hop_ctx_spawn(ctx, first_joiner, NULL);

    hop_yield(ctx);
    CHECK(hop_join(ctx, second_joiner_target) == NULL);

    hop_join(ctx, a);
    CHECK(second_joiner_first_result == 9);
}

int main(void) {
    RUN(join_returns_result);
    RUN(join_after_task_finished);
    RUN(self_join_returns_null);
    RUN(double_join_returns_null);
    RUN(join_invalid_id_returns_null);
    RUN(second_joiner_returns_null);
    return TEST_RESULT();
}
