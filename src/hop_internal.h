#ifndef HOP_INTERNAL_H
#define HOP_INTERNAL_H

#include "hop.h"
#include "arch/arch.h"

#include <stdbool.h>
#include <stddef.h>

typedef enum {
    HOP_TASK_FREE = 0,
    HOP_TASK_READY,
    HOP_TASK_RUNNING,
    HOP_TASK_WAITING,
    HOP_TASK_SLEEPING,
    HOP_TASK_DONE
} HopTaskState;

typedef struct {
    HopArchCtx arch_ctx;

    void *stack;
    size_t stack_size;

    HopTaskFn fn;
    void *arg;
    void *result;

    HopTaskState state;
    union {
        HopTaskId waiter_id;
        uint32_t next_free;
    };
    bool detached;
} HopTask;

#endif // HOP_INTERNAL_H
