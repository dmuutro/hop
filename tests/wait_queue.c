#include "test.h"
#include "../src/scheduler.h"
#include "../src/wait_queue.h"

static void empty_and_single_node(HopCtx *ctx) {
    (void)ctx;
    HopWaitQueue q = {0};
    HopWaitNode stale = {0};
    HopWaitNode node = { .next = &stale, .task_id = 0 };

    CHECK(hop_wait_empty(&q));
    CHECK(hop_wait_pop(&q) == NULL);
    hop_wait_push(&q, &node);
    CHECK(!hop_wait_empty(&q));
    CHECK(q.head == &node && q.tail == &node);
    CHECK(node.next == NULL);
    CHECK(hop_wait_pop(&q) == &node);
    CHECK(q.head == NULL && q.tail == NULL);
    CHECK(hop_wait_empty(&q));
}

static void fifo_with_node_reuse(HopCtx *ctx) {
    (void)ctx;
    HopWaitQueue q = {0};
    HopWaitNode a = {0}, b = {0}, c = {0};

    hop_wait_push(&q, &a);
    hop_wait_push(&q, &b);
    hop_wait_push(&q, &c);
    CHECK(q.tail == &c);
    CHECK(hop_wait_pop(&q) == &a);
    CHECK(a.next == NULL);

    hop_wait_push(&q, &a);
    CHECK(hop_wait_pop(&q) == &b);
    CHECK(b.next == NULL);
    CHECK(hop_wait_pop(&q) == &c);
    CHECK(c.next == NULL);
    CHECK(q.head == &a && q.tail == &a);
    CHECK(hop_wait_pop(&q) == &a);
    CHECK(hop_wait_pop(&q) == NULL);
    CHECK(q.tail == NULL);
}

static void *park_waiter(HopCtx *ctx, void *arg) {
    HopWaitNode node = { .task_id = ctx->task_id };
    hop_wait_push(arg, &node);
    hop_park(ctx);
    CHECK(node.next == NULL);
    return V(42);
}

static void stack_nodes_survive_parking(HopCtx *ctx) {
    HopWaitQueue q = {0};
    HopTaskId ids[3];
    for (int i = 0; i < 3; ++i) {
        ids[i] = hop_ctx_spawn(ctx, park_waiter, &q);
        CHECK(ids[i] != HOP_INVALID_TASK_ID);
    }
    hop_yield(ctx);

    for (int i = 0; i < 3; ++i) {
        HopWaitNode *node = hop_wait_pop(&q);
        CHECK(node && node->task_id == ids[i]);
        if (!node) return;
        hop_unpark(ctx->sched, node->task_id);
        CHECK(hop_join(ctx, ids[i]) == V(42));
    }
    CHECK(hop_wait_empty(&q));
    CHECK(ctx->sched->waiting_count == 0);
}

int main(void) {
    RUN(empty_and_single_node);
    RUN(fifo_with_node_reuse);
    RUN(stack_nodes_survive_parking);
    return TEST_RESULT();
}
