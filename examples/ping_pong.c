#include "hop.h"

#include <stdio.h>

typedef struct {
    const char *label;
    int         turns;
} PingPongArg;

void *worker(HopCtx *ctx, void *arg) {
    PingPongArg *cfg = (PingPongArg *)arg;

    for (int i = 1; i <= cfg->turns; ++i) {
        printf("%s (%d/%d)\n", cfg->label, i, cfg->turns);
        hop_yield(ctx);
    }

    return NULL;
}

static void *root_task(HopCtx *ctx, void *arg) {
    (void)arg;

    PingPongArg ping_cfg = { .label = "ping", .turns = 5 };
    PingPongArg pong_cfg = { .label = "pong", .turns = 5 };

    HopTaskId ping = hop_ctx_spawn(ctx, worker, &ping_cfg);
    HopTaskId pong = hop_ctx_spawn(ctx, worker, &pong_cfg);

    hop_join(ctx, ping);
    hop_join(ctx, pong);

    printf("done!\n");

    return NULL;
}

int main(void) {
    HopScheduler *sched = hop_scheduler_create();
    if (!sched) {
        fprintf(stderr, "failed to create scheduler\n");
        return 1;
    }

    hop_spawn(sched, root_task, NULL);
    hop_scheduler_run(sched);
    hop_scheduler_destroy(sched);

    return 0;
}

