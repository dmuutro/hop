#include "test.h"

static void slot_reused_after_join(HopCtx *ctx) {
    HopTaskId t = hop_ctx_spawn(ctx, task_return_arg, V(1));
    hop_join(ctx, t);
    HopTaskId u = hop_ctx_spawn(ctx, task_return_arg, V(2));
    CHECK(u == t);
    hop_join(ctx, u);
}

static void finished_unjoined_slot_not_reused(HopCtx *ctx) {
    HopTaskId a = hop_ctx_spawn(ctx, task_return_arg, V(1));
    hop_yield(ctx);
    HopTaskId b = hop_ctx_spawn(ctx, task_return_arg, V(2));
    CHECK(b != a);
    CHECK(I(hop_join(ctx, a)) == 1);
    CHECK(I(hop_join(ctx, b)) == 2);
}

static HopTaskId window_target;
static int window_b_yields;
static intptr_t window_a_result, window_b_result;

static void *window_joiner_a(HopCtx *ctx, void *arg) {
    (void)arg;
    window_a_result = I(hop_join(ctx, window_target));
    return NULL;
}

static void *window_joiner_b(HopCtx *ctx, void *arg) {
    (void)arg;
    for (int i = 0; i < window_b_yields; ++i) hop_yield(ctx);
    window_b_result = I(hop_join(ctx, window_target));
    return NULL;
}

static void wake_window_frees_slot_once(HopCtx *ctx) {
    for (window_b_yields = 0; window_b_yields < 4; ++window_b_yields) {
        window_a_result = window_b_result = 0;
        window_target = hop_ctx_spawn(ctx, task_yield_then_return_arg, V(8));
        HopTaskId a = hop_ctx_spawn(ctx, window_joiner_a, NULL);
        HopTaskId b = hop_ctx_spawn(ctx, window_joiner_b, NULL);
        hop_join(ctx, a);
        hop_join(ctx, b);

        CHECK((window_a_result == 8) != (window_b_result == 8));

        HopTaskId ids[4];
        for (int i = 0; i < 4; ++i) {
            ids[i] = hop_ctx_spawn(ctx, task_return_arg, NULL);
        }
        for (int i = 0; i < 4; ++i) {
            for (int j = i + 1; j < 4; ++j) CHECK(ids[i] != ids[j]);
        }
        for (int i = 0; i < 4; ++i) hop_join(ctx, ids[i]);
    }
}

static void many_tasks_survive_pool_growth(HopCtx *ctx) {
    enum { MANY = 200 };
    HopTaskId ids[MANY];
    for (int i = 0; i < MANY; ++i) {
        ids[i] = hop_ctx_spawn(ctx, task_yield_then_return_arg, V(i + 1));
        CHECK(ids[i] >= 0);
    }
    for (int i = 0; i < MANY; ++i) {
        CHECK(I(hop_join(ctx, ids[i])) == i + 1);
    }

    for (int i = 0; i < MANY; ++i) {
        HopTaskId id = hop_ctx_spawn(ctx, task_return_arg, V(i + 1));
        CHECK(id == ids[MANY - 1 - i]);
    }
    for (int i = 0; i < MANY; ++i) {
        CHECK(I(hop_join(ctx, ids[i])) == MANY - i);
    }
}

static void *join_root_and_reuse_slot(HopCtx *ctx, void *arg) {
    (void)arg;
    hop_join(ctx, 0);
    HopTaskId id = hop_ctx_spawn(ctx, task_return_arg, V(42));
    CHECK(id == 0);
    CHECK(I(hop_join(ctx, id)) == 42);
    return NULL;
}

static void slot_zero_can_be_reused(HopCtx *ctx) {
    CHECK(hop_ctx_spawn(ctx, join_root_and_reuse_slot, NULL) != HOP_INVALID_TASK_ID);
    hop_yield(ctx);
}

int main(void) {
    RUN(slot_zero_can_be_reused);
    RUN(slot_reused_after_join);
    RUN(finished_unjoined_slot_not_reused);
    RUN(wake_window_frees_slot_once);
    RUN(many_tasks_survive_pool_growth);
    return TEST_RESULT();
}
