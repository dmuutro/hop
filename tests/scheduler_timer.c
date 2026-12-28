#include "test.h"
#include "../src/os/os.h"
#include "../src/scheduler.h"

// Supply both clock symbols so the static linker skips timer_posix.o.
// Time advances only during idle waits or when a test advances it explicitly.
static HopInstant now = 100;
static int idle_waits;

HopInstant hop_now(void) {
    return now;
}

void hop_os_sleep_until(HopInstant deadline) {
    CHECK(deadline > now);
    now = deadline;
    ++idle_waits;
}

static void *mark_ran(HopCtx *ctx, void *arg) {
    (void)ctx;
    *(int *)arg = 1;
    return arg;
}

static void expired_and_zero_sleep_do_not_yield(HopCtx *ctx) {
    int ran = 0;
    HopTaskId id = hop_ctx_spawn(ctx, mark_ran, &ran);
    hop_sleep(ctx, 0);
    hop_sleep_until(ctx, now);
    hop_sleep_until(ctx, now - 1);
    CHECK(!ran);
    CHECK(hop_join(ctx, id) == &ran);
}

static void long_sleep_does_not_overflow(HopCtx *ctx) {
    HopInstant start = now;
    idle_waits = 0;
    hop_sleep(ctx, UINT64_MAX);
    CHECK(now == UINT64_MAX);
    CHECK(idle_waits == 1);
    now = start;
}

static void *sleeper(HopCtx *ctx, void *arg) {
    HopInstant deadline = now + I(arg);
    hop_sleep_until(ctx, deadline);
    CHECK(now == deadline);
    return arg;
}

static void overlapping_sleeps_and_join(HopCtx *ctx) {
    HopInstant start = now;
    idle_waits = 0;
    HopTaskId slow = hop_ctx_spawn(ctx, sleeper, V(30));
    HopTaskId fast = hop_ctx_spawn(ctx, sleeper, V(10));
    HopTaskId other = hop_ctx_spawn(ctx, sleeper, V(10));
    hop_yield(ctx);
    CHECK(now == start);
    CHECK(hop_join(ctx, slow) == V(30));
    CHECK(hop_join(ctx, fast) == V(10));
    CHECK(hop_join(ctx, other) == V(10));
    CHECK(now == start + 30);
    CHECK(idle_waits == 2);
}

static void *advance_clock(HopCtx *ctx, void *arg) {
    for (int i = 0; i < 8 && !*(int *)arg; ++i) {
        ++now;
        hop_yield(ctx);
    }
    CHECK(*(int *)arg);
    return arg;
}

static void ready_tasks_do_not_starve_timers(HopCtx *ctx) {
    int awake = 0;
    HopInstant start = now;
    idle_waits = 0;
    HopTaskId worker = hop_ctx_spawn(ctx, advance_clock, &awake);
    hop_sleep(ctx, 3);
    CHECK(now >= start + 3);
    awake = 1;
    CHECK(hop_join(ctx, worker) == &awake);
    CHECK(idle_waits == 0);
}

static void *observe_waiters(HopCtx *ctx, void *arg) {
    CHECK(ctx->sched->waiting_count == 2);
    now += 10;
    hop_yield(ctx);
    CHECK(ctx->sched->waiting_count == 1);
    hop_yield(ctx);
    CHECK(ctx->sched->waiting_count == 0);
    return arg;
}

static void unpark_updates_count_before_resume(HopCtx *ctx) {
    HopTaskId child = hop_ctx_spawn(ctx, sleeper, V(10));
    HopTaskId observer = hop_ctx_spawn(ctx, observe_waiters, V(42));
    CHECK(hop_join(ctx, child) == V(10));
    CHECK(hop_join(ctx, observer) == V(42));
    CHECK(ctx->sched->waiting_count == 0);
}

int main(void) {
    RUN(unpark_updates_count_before_resume);
    RUN(expired_and_zero_sleep_do_not_yield);
    RUN(long_sleep_does_not_overflow);
    RUN(overlapping_sleeps_and_join);
    RUN(ready_tasks_do_not_starve_timers);
    return TEST_RESULT();
}
