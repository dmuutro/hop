#ifndef HOP_TASK_QUEUE_H
#define HOP_TASK_QUEUE_H

#include "hop.h"
#include <stdbool.h>
#include <stddef.h>

typedef struct {
    HopTaskId *data;
    size_t head;
    size_t tail;
    size_t len;
    size_t cap;
} HopTaskQueue;

bool hop_tq_push(HopTaskQueue *q, HopTaskId item);
HopTaskId hop_tq_pop(HopTaskQueue *q);

#endif // HOP_TASK_QUEUE_H
