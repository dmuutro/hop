#include "hop.h"
#include <stdio.h>

static void *producer(HopCtx *ctx, void *arg) {
    HopChannel *ch = arg;

    for (int i = 1; i <= 5; ++i) {
        printf("sending %d\n", i);
        hop_ch_send(ctx, ch, &i);
        hop_sleep(ctx, hop_millis(200));
    }

    hop_ch_close(ctx, ch);
    return NULL;
}

static void *consumer(HopCtx *ctx, void *arg) {
    HopChannel *ch = arg;

    int value;
    while (hop_ch_recv(ctx, ch, &value)) {
        printf("received %d\n", value);
    }

    printf("channel closed\n");
    return NULL;
}

int main(void) {
    HopScheduler *sched = hop_scheduler_create();
    if (!sched) return 1;

    HopChannel *ch = hop_ch_create(sizeof(int));
    if (!ch) {
        hop_scheduler_destroy(sched);
        return 1;
    }

    int ok = hop_spawn(sched, producer, ch) >= 0 && hop_spawn(sched, consumer, ch) >= 0;
    if (ok) hop_scheduler_run(sched);

    hop_ch_destroy(ch);
    hop_scheduler_destroy(sched);
    return ok ? 0 : 1;
}
