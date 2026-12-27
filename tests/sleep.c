#include "test.h"
#include "../src/os/os.h"

static void duration_conversions(HopCtx *ctx) {
    (void)ctx;
    CHECK(hop_nanos(42) == 42);
    CHECK(hop_micros(42) == 42000);
    CHECK(hop_millis(42) == 42000000);
    CHECK(hop_secs(5) == 5000000000ULL);
}

static void real_clock_and_idle_sleep(HopCtx *ctx) {
    HopInstant start = hop_now();
    CHECK(start > 0);
    if (!start) return;

    hop_os_sleep_until(start);
    HopInstant deadline = hop_now() + hop_millis(2);
    hop_sleep_until(ctx, deadline);
    CHECK(hop_now() >= deadline);

    start = hop_now();
    hop_sleep(ctx, hop_millis(2));
    CHECK(hop_now() >= start + hop_millis(2));
}

int main(void) {
    RUN(duration_conversions);
    RUN(real_clock_and_idle_sleep);
    return TEST_RESULT();
}
