#include "channel.h"
#include "hop.h"
#include "scheduler.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>

HopChannel *hop_ch_create(size_t elem_size) {
    HopChannel *ch = calloc(1, sizeof(HopChannel));

    if (!ch) return NULL;

    ch->elem_size = elem_size;

    return ch;
}

void hop_ch_destroy(HopChannel *ch) {
    if (!ch) return;

    assert(hop_wait_empty(&ch->receivers));
    assert(hop_wait_empty(&ch->senders));

    free(ch);
}

bool hop_ch_recv(HopCtx *ctx, HopChannel *ch, void *out) {
    HopScheduler *sched = ctx->sched;

    if (ch->closed) return false;

    if (!hop_wait_empty(&ch->senders)) {
        HopChannelWaiter *sender = (HopChannelWaiter *)hop_wait_pop(&ch->senders);
        memcpy(out, sender->src, ch->elem_size);
        sender->success = true;
        hop_unpark(sched, sender->node.task_id);
        return true;
    }

    HopChannelWaiter waiter = { .node = { .task_id = ctx->task_id }, .dst = out };
    hop_wait_push(&ch->receivers, &waiter.node);
    hop_park(ctx);

    return waiter.success;
}

bool hop_ch_send(HopCtx *ctx, HopChannel *ch, const void *data) {
    HopScheduler *sched = ctx->sched;

    if (ch->closed) return false;

    if (!hop_wait_empty(&ch->receivers)) {
        HopChannelWaiter *receiver = (HopChannelWaiter *)hop_wait_pop(&ch->receivers);
        memcpy(receiver->dst, data, ch->elem_size);
        receiver->success = true;
        hop_unpark(sched, receiver->node.task_id);
        return true;
    }

    HopChannelWaiter waiter = { .node = { .task_id = ctx->task_id }, .src = data };
    hop_wait_push(&ch->senders, &waiter.node);
    hop_park(ctx);

    return waiter.success;
}

void hop_ch_close(HopCtx *ctx, HopChannel *ch) {
    if (ch->closed) return;

    HopScheduler *sched = ctx->sched;

    ch->closed = true;

    HopChannelWaiter *waiter = NULL;

    while ((waiter = (HopChannelWaiter *)hop_wait_pop(&ch->receivers))) {
        waiter->success = false;
        hop_unpark(sched, waiter->node.task_id);
    }

    while ((waiter = (HopChannelWaiter *)hop_wait_pop(&ch->senders))) {
        waiter->success = false;
        hop_unpark(sched, waiter->node.task_id);
    }
}
