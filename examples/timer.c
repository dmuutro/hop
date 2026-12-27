#include "hop.h"
#include <stdio.h>

static void *sleeper(HopCtx *ctx, void *arg) {
    unsigned ms = *(unsigned *)arg;
    printf("Sleeping for %u ms\n", ms);
    hop_sleep(ctx, hop_millis(ms));
    printf("Awake after %u ms\n", ms);
    return NULL;
}

int main(void) {
    HopScheduler *sched = hop_scheduler_create();
    if (!sched) return 1;

    unsigned delays[] = {2500, 500, 1000};
    for (size_t i = 0; i < sizeof(delays) / sizeof(delays[0]); ++i) {
        if (hop_spawn(sched, sleeper, &delays[i]) < 0) {
            hop_scheduler_destroy(sched);
            return 1;
        }
    }

    hop_scheduler_run(sched);
    hop_scheduler_destroy(sched);
    return 0;
}
