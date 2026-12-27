#ifndef HOP_TASK_POOL_H
#define HOP_TASK_POOL_H

#include "hop_internal.h"

typedef struct {
    HopTask *data;
    size_t len;
    size_t cap;

    HopTaskId free_head;
} HopTaskPool;

HopTaskId hop_pool_acquire(HopTaskPool *pool);
void hop_pool_release(HopTaskPool *pool, HopTaskId id);
HopTask *hop_pool_get(HopTaskPool *pool, HopTaskId id);
void hop_pool_destroy(HopTaskPool *pool);

#endif // HOP_TASK_POOL_H
