#include "test.h"
#include "../src/scheduler.h"

static HopChannel *ch;

static void *sender(HopCtx *ctx, void *arg) {
    int value = (int)I(arg);
    return V(hop_ch_send(ctx, ch, &value));
}

static void *receiver(HopCtx *ctx, void *arg) {
    return V(hop_ch_recv(ctx, ch, arg));
}

static void waiting_receivers_get_values_in_order(HopCtx *ctx) {
    ch = hop_ch_create(sizeof(int));
    HopTaskId ids[3];
    int out[3] = {-1, -1, -1};
    for (int i = 0; i < 3; ++i) ids[i] = hop_ctx_spawn(ctx, receiver, &out[i]);
    hop_yield(ctx);

    for (int i = 0; i < 3; ++i) {
        int value = i + 10;
        CHECK(hop_ch_send(ctx, ch, &value));
    }
    for (int i = 0; i < 3; ++i) {
        CHECK(hop_join(ctx, ids[i]) == V(true));
        CHECK(out[i] == i + 10);
    }
    hop_ch_destroy(ch);
}

static void waiting_senders_are_received_in_order(HopCtx *ctx) {
    ch = hop_ch_create(sizeof(int));
    HopTaskId ids[3];
    for (int i = 0; i < 3; ++i) ids[i] = hop_ctx_spawn(ctx, sender, V(i + 10));
    hop_yield(ctx);

    for (int i = 0; i < 3; ++i) {
        int value = -1;
        CHECK(hop_ch_recv(ctx, ch, &value));
        CHECK(value == i + 10);
    }
    for (int i = 0; i < 3; ++i) CHECK(hop_join(ctx, ids[i]) == V(true));
    hop_ch_destroy(ch);
}

static void copies_exactly_one_element(HopCtx *ctx) {
    ch = hop_ch_create(1);
    char out[2] = {0, 99}, data[2] = {7, 8};
    HopTaskId id = hop_ctx_spawn(ctx, receiver, out);
    hop_yield(ctx);
    CHECK(hop_ch_send(ctx, ch, data));
    CHECK(hop_join(ctx, id) == V(true));
    CHECK(out[0] == 7 && out[1] == 99);
    hop_ch_destroy(ch);
}

static void close_wakes_waiting_receivers(HopCtx *ctx) {
    ch = hop_ch_create(sizeof(int));
    HopTaskId ids[3];
    int out[3] = {-1, -1, -1};
    for (int i = 0; i < 3; ++i) ids[i] = hop_ctx_spawn(ctx, receiver, &out[i]);
    hop_yield(ctx);

    hop_ch_close(ctx, ch);
    for (int i = 0; i < 3; ++i) {
        CHECK(hop_join(ctx, ids[i]) == V(false));
        CHECK(out[i] == -1);
    }
    hop_ch_destroy(ch);
}

static void close_wakes_waiting_senders(HopCtx *ctx) {
    ch = hop_ch_create(sizeof(int));
    HopTaskId ids[3];
    for (int i = 0; i < 3; ++i) ids[i] = hop_ctx_spawn(ctx, sender, V(i));
    hop_yield(ctx);

    hop_ch_close(ctx, ch);
    for (int i = 0; i < 3; ++i) CHECK(hop_join(ctx, ids[i]) == V(false));
    hop_ch_destroy(ch);
}

static void closed_channel_rejects_send_and_recv(HopCtx *ctx) {
    ch = hop_ch_create(sizeof(int));
    hop_ch_close(ctx, ch);
    hop_ch_close(ctx, ch);

    int value = 5;
    CHECK(!hop_ch_send(ctx, ch, &value));
    CHECK(!hop_ch_recv(ctx, ch, &value));
    CHECK(value == 5);
    hop_ch_destroy(ch);
}

static void delivered_value_survives_close(HopCtx *ctx) {
    ch = hop_ch_create(sizeof(int));
    int out = -1, value = 42;
    HopTaskId id = hop_ctx_spawn(ctx, receiver, &out);
    hop_yield(ctx);

    CHECK(hop_ch_send(ctx, ch, &value));
    hop_ch_close(ctx, ch);

    CHECK(hop_join(ctx, id) == V(true));
    CHECK(out == 42);
    hop_ch_destroy(ch);
}

static void *producer(HopCtx *ctx, void *arg) {
    int count = (int)I(arg);
    for (int i = 0; i < count; ++i) CHECK(hop_ch_send(ctx, ch, &i));
    hop_ch_close(ctx, ch);
    return NULL;
}

static void receive_until_closed(HopCtx *ctx) {
    ch = hop_ch_create(sizeof(int));
    HopTaskId id = hop_ctx_spawn(ctx, producer, V(1000));

    int value, count = 0;
    while (hop_ch_recv(ctx, ch, &value)) {
        CHECK(value == count);
        ++count;
    }
    CHECK(count == 1000);

    hop_join(ctx, id);
    CHECK(ctx->sched->waiting_count == 0);
    hop_ch_destroy(ch);
}

enum { WORKERS = 4, PER_WORKER = 250 };

static int times_seen[WORKERS * PER_WORKER];

static void *send_range(HopCtx *ctx, void *arg) {
    int first = (int)I(arg) * PER_WORKER;
    for (int i = 0; i < PER_WORKER; ++i) {
        int value = first + i;
        CHECK(hop_ch_send(ctx, ch, &value));
        if (i % 7 == I(arg)) hop_yield(ctx);
    }
    return NULL;
}

static void *count_values(HopCtx *ctx, void *arg) {
    int value;
    for (int i = 0; hop_ch_recv(ctx, ch, &value); ++i) {
        ++times_seen[value];
        if (i % 5 == I(arg)) hop_yield(ctx);
    }
    return NULL;
}

static void many_senders_and_receivers(HopCtx *ctx) {
    ch = hop_ch_create(sizeof(int));
    HopTaskId senders[WORKERS], receivers[WORKERS];
    for (int i = 0; i < WORKERS; ++i) {
        senders[i] = hop_ctx_spawn(ctx, send_range, V(i));
        receivers[i] = hop_ctx_spawn(ctx, count_values, V(i));
    }

    for (int i = 0; i < WORKERS; ++i) hop_join(ctx, senders[i]);
    hop_ch_close(ctx, ch);
    for (int i = 0; i < WORKERS; ++i) hop_join(ctx, receivers[i]);

    for (int i = 0; i < WORKERS * PER_WORKER; ++i) CHECK(times_seen[i] == 1);
    CHECK(ctx->sched->waiting_count == 0);
    hop_ch_destroy(ch);
}

int main(void) {
    RUN(waiting_receivers_get_values_in_order);
    RUN(waiting_senders_are_received_in_order);
    RUN(copies_exactly_one_element);
    RUN(close_wakes_waiting_receivers);
    RUN(close_wakes_waiting_senders);
    RUN(closed_channel_rejects_send_and_recv);
    RUN(delivered_value_survives_close);
    RUN(receive_until_closed);
    RUN(many_senders_and_receivers);
    return TEST_RESULT();
}
