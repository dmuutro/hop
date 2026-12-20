#ifndef HOP_SCHEDULER_H
#define HOP_SCHEDULER_H

#include "hop_internal.h"
#include <stdlib.h>
#include <stdbool.h>

typedef struct {
    HopTask *data;
    size_t len;
    size_t cap;
} HopTaskPool;

typedef struct {
    HopTaskId *data;
    size_t head;
    size_t tail;
    size_t len;
    size_t cap;
} HopTaskQueue;

typedef struct {
    HopTaskId *data;
    size_t len;
    size_t cap;
} HopFreeTasks;

struct HopScheduler {
    HopTaskPool tasks;
    HopTaskQueue ready_queue;
    HopFreeTasks free_tasks; 
    size_t waiting_count;

    HopArchCtx main_ctx;
    HopTaskId current_task_id;
};

#endif // HOP_SCHEDULER_H
