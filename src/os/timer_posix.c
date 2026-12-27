#define _POSIX_C_SOURCE 200809L
#include "../panic.h"
#include "os.h"
#include <errno.h>
#include <time.h>

HopInstant hop_now(void) {
    struct timespec ts;
    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0) {
        hop_panic("clock_gettime(CLOCK_MONOTONIC) failed");
    }

    return hop_secs(ts.tv_sec) + ts.tv_nsec;
}

void hop_os_sleep_until(HopInstant deadline) {
    for (;;) {
        HopInstant now = hop_now();
        if (now >= deadline) return;

        HopDuration remaining = deadline - now;

        struct timespec ts = {
            .tv_sec = remaining / 1000000000,
            .tv_nsec = remaining % 1000000000,
        };

        if (nanosleep(&ts, NULL) == -1 && errno != EINTR) {
            hop_panic("nanosleep failed");
        }
    }
}
