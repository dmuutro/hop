#include "task_pool.h"
#include "os/os.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>

#define HOP_DEFAULT_STACK_SIZE (256 * 1024)

static bool hop_pool_grow(HopTaskPool *pool) {
    size_t new_cap = pool->cap ? pool->cap * 2 : 64;

    HopTask *new_data = realloc(pool->data, new_cap * sizeof(HopTask));
    if (!new_data) return false;

    memset(new_data + pool->cap, 0, (new_cap - pool->cap) * sizeof(HopTask));

    pool->data = new_data;
    pool->cap = new_cap;

    return true;
}

HopTask *hop_pool_get(HopTaskPool *pool, HopTaskId id) {
    if (id < 0 || (size_t)id >= pool->len) return NULL;

    return &pool->data[id];
}

HopTaskId hop_pool_acquire(HopTaskPool *pool) {
    if (pool->free_head != HOP_INVALID_TASK_ID) {
        HopTaskId id = pool->free_head;
        HopTask *task = &pool->data[id];
        assert(task->state == HOP_TASK_FREE);
        pool->free_head = task->next_free;
        return id;
    }

    if (pool->len >= pool->cap) {
        if (!hop_pool_grow(pool)) return HOP_INVALID_TASK_ID;
    }

    HopTaskId task_id = pool->len;
    pool->len += 1;
    HopTask *task = &pool->data[task_id];

    task->stack = hop_stack_alloc(HOP_DEFAULT_STACK_SIZE);

    if (!task->stack) {
        pool->len -= 1;
        return HOP_INVALID_TASK_ID;
    }

    task->stack_size = HOP_DEFAULT_STACK_SIZE;

    return task_id;
}

void hop_pool_release(HopTaskPool *pool, HopTaskId task_id) {
    HopTask *task = hop_pool_get(pool, task_id);
    assert(task && task->state != HOP_TASK_FREE);
    task->state = HOP_TASK_FREE;
    task->fn = NULL;
    task->arg = NULL;
    task->result = NULL;
    task->detached = false;

    task->next_free = pool->free_head;
    pool->free_head = task_id;
}

void hop_pool_destroy(HopTaskPool *pool) {
    if (!pool) return;

    if (pool->data) {
        for (size_t i = 0; i < pool->len; ++i) {
            hop_stack_free(pool->data[i].stack, pool->data[i].stack_size);
        }

        free(pool->data);
    }

    *pool = (HopTaskPool){ .free_head = HOP_INVALID_TASK_ID };
}
