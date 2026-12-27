#include "task_queue.h"
#include <stdlib.h>

static bool hop_tq_grow(HopTaskQueue *q) {
    size_t new_cap = q->cap ? q->cap * 2 : 64;
    HopTaskId *new_data = malloc(new_cap * sizeof(HopTaskId));
    if (!new_data) return false;

    for (size_t i = 0; i < q->len; ++i) {
        new_data[i] = q->data[(q->head + i) & (q->cap - 1)];
    }

    free(q->data);
    q->data = new_data;
    q->head = 0;
    q->tail = q->len;
    q->cap = new_cap;

    return true;
}

bool hop_tq_push(HopTaskQueue *q, HopTaskId item) {
    if (q->len >= q->cap) {
        if (!hop_tq_grow(q)) return false;
    }

    q->data[q->tail] = item;
    q->tail = (q->tail + 1) & (q->cap - 1);
    q->len += 1;

    return true;
}

HopTaskId hop_tq_pop(HopTaskQueue *q) {
    if (q->len == 0) return HOP_INVALID_TASK_ID;

    HopTaskId popped = q->data[q->head];
    q->head = (q->head + 1) & (q->cap - 1);
    q->len -= 1;

    return popped;
}

