#ifndef HOP_SCHEDULER_H
#define HOP_SCHEDULER_H

#include <stdlib.h>
#include <stdbool.h>

#include "task_pool.h"
#include "task_queue.h"
#include "timer.h"

struct HopCtx {
    HopScheduler *sched;
    HopTaskId task_id;
};

struct HopScheduler {
    HopTaskPool tasks;
    HopTaskQueue ready_queue;
    HopTimerHeap timer_heap;
    size_t waiting_count;

    HopArchCtx main_ctx;
    HopTaskId current_task_id;
};

void hop_park(HopCtx *ctx);
void hop_unpark(HopScheduler *sched, HopTaskId task_id);

#endif // HOP_SCHEDULER_H
