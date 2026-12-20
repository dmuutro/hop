#include "scheduler.h"
#include "os/os.h"
#include <assert.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>

#define HOP_DEFAULT_STACK_SIZE (256 * 1024)

struct HopCtx {
    HopScheduler *sched;
    HopTaskId task_id;
};

static bool hop_pool_grow(HopTaskPool *pool) {
    size_t new_cap = pool->cap ? pool->cap * 2 : 64;

    HopTask *new_data = realloc(pool->data, new_cap * sizeof(HopTask));
    if (!new_data) return false;

    memset(new_data + pool->cap, 0, (new_cap - pool->cap) * sizeof(HopTask));

    pool->data = new_data;
    pool->cap = new_cap;

    return true;
}

static HopTask *hop_get_task(HopTaskPool *pool, HopTaskId id) {
    if (id < 0 || (size_t)id >= pool->len) return NULL;

    return &pool->data[id];
}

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

static bool hop_tq_push(HopTaskQueue *q, HopTaskId item) {
    if (q->len >= q->cap) {
        if (!hop_tq_grow(q)) return false;
    }

    q->data[q->tail] = item;
    q->tail = (q->tail + 1) & (q->cap - 1);
    q->len += 1;

    return true;
}

static HopTaskId hop_tq_pop(HopTaskQueue *q) {
    if (q->len == 0) return -1;

    HopTaskId popped = q->data[q->head];
    q->head = (q->head + 1) & (q->cap - 1);
    q->len -= 1;

    return popped;
}

static bool hop_ft_grow(HopFreeTasks *ft) {
    size_t new_cap = ft->cap ? ft->cap * 2 : 64;

    HopTaskId *new_data = realloc(ft->data, new_cap * sizeof(HopTaskId));
    if (!new_data) return false;

    ft->data = new_data;
    ft->cap = new_cap;
    return true;
}

static bool hop_ft_push(HopFreeTasks *ft, HopTaskId item) {
    if (ft->len >= ft->cap) {
        if (!hop_ft_grow(ft)) return false;
    }

    ft->data[ft->len] = item;
    ft->len += 1;

    return true;
}

static HopTaskId hop_ft_pop(HopFreeTasks *ft) {
    if (ft->len == 0) return -1;

    HopTaskId popped = ft->data[ft->len - 1];
    ft->len -= 1;

    return popped;
}

static void hop_task_entry(HopTaskId task_id, HopScheduler *sched) {
    HopCtx ctx = {
        .sched = sched,
        .task_id = task_id
    };

    HopTask *task = hop_get_task(&sched->tasks, task_id);
    void *result = task->fn(&ctx, task->arg);

    task = hop_get_task(&sched->tasks, task_id);
    task->result = result;
    task->state = HOP_TASK_DONE;

    hop_arch_ctx_swap(&task->arch_ctx, &sched->main_ctx);
}

HopScheduler *hop_scheduler_create(void) {
    return calloc(1, sizeof(HopScheduler));
}

void hop_scheduler_destroy(HopScheduler *sched) {
    for (size_t i = 0; i < sched->tasks.len; ++i) {
        HopTask *task = &sched->tasks.data[i];
        if (task->stack) {
            hop_stack_free(task->stack, task->stack_size);
        }
    }
    free(sched->tasks.data);
    free(sched->ready_queue.data);
    free(sched->free_tasks.data);

    free(sched);
}

HopTaskId hop_get_next_task_id(HopScheduler *sched) {
    if (sched->free_tasks.len != 0) return hop_ft_pop(&sched->free_tasks);

    if (sched->tasks.len >= sched->tasks.cap) {
        if (!hop_pool_grow(&sched->tasks)) return -1;
    }

    HopTaskId task_id = sched->tasks.len;
    sched->tasks.len += 1;

    return task_id;
}

HopTaskId hop_spawn(HopScheduler *sched, HopTaskFn fn, void *arg) {
    HopTaskId task_id = hop_get_next_task_id(sched);
    HopTask *task = hop_get_task(&sched->tasks, task_id);
    if (!task) return -1;

    if (!task->stack) {
        void *stack = hop_stack_alloc(HOP_DEFAULT_STACK_SIZE);
        if (!stack) {
            task->state = HOP_TASK_FREE;
            hop_ft_push(&sched->free_tasks, task_id);
            return -1;
        }
        task->stack = stack;
        task->stack_size = HOP_DEFAULT_STACK_SIZE;
    }

    void *stack_top = (char *)task->stack + task->stack_size;
    task->state = HOP_TASK_READY;
    task->fn = fn;
    task->arg = arg;
    task->result = NULL;
    task->waiter_id = -1;
    hop_arch_ctx_init(&task->arch_ctx, stack_top, hop_task_entry, task_id, sched);

    if (!hop_tq_push(&sched->ready_queue, task_id)) {
        task->state = HOP_TASK_FREE;
        hop_ft_push(&sched->free_tasks, task_id);
        return -1;
    }

    return task_id;
}

HopTaskId hop_ctx_spawn(HopCtx *ctx, HopTaskFn fn, void *arg) {
    return hop_spawn(ctx->sched, fn, arg);
}

void *hop_join(HopCtx *ctx, HopTaskId task_id) {
    HopTask *task = hop_get_task(&ctx->sched->tasks, task_id);

    if (!task || task->state == HOP_TASK_FREE) {
        return NULL;
    }

    if (task->waiter_id >= 0 || task_id == ctx->task_id) {
        return NULL;
    }

    task->detached = false;

    if (task->state == HOP_TASK_DONE) {
        task->state = HOP_TASK_FREE;
        hop_ft_push(&ctx->sched->free_tasks, task_id);
        return task->result;
    }

    HopTaskId wid = ctx->task_id;
    HopTask *waiter = hop_get_task(&ctx->sched->tasks, wid);
    if (!waiter) {
        return NULL;
    }

    waiter->state = HOP_TASK_WAITING;
    task->waiter_id = wid;
    ctx->sched->waiting_count += 1;

    hop_arch_ctx_swap(&waiter->arch_ctx, &ctx->sched->main_ctx);

    task = hop_get_task(&ctx->sched->tasks, task_id);
    task->waiter_id = -1;
    ctx->sched->waiting_count -= 1;
    task->state = HOP_TASK_FREE;
    hop_ft_push(&ctx->sched->free_tasks, task_id);

    return task->result;
}

void hop_detach(HopCtx *ctx, HopTaskId task_id) {
    HopTask *task = hop_get_task(&ctx->sched->tasks, task_id);

    if (!task || task->state == HOP_TASK_FREE) {
        return;
    }

    if (task->waiter_id >= 0) return;

    if (task->state == HOP_TASK_DONE) {
        task->state = HOP_TASK_FREE;
        hop_ft_push(&ctx->sched->free_tasks, task_id);
        return;
    }

    task->detached = true;
}

void hop_yield(HopCtx *ctx) {
    HopTask *task = hop_get_task(&ctx->sched->tasks, ctx->task_id);
    if (!task) return;

    task->state = HOP_TASK_READY;

    hop_arch_ctx_swap(&task->arch_ctx, &ctx->sched->main_ctx);
}

void hop_scheduler_run(HopScheduler *sched) {
    HopTaskId cur_task_id = -1;
    while ((cur_task_id = hop_tq_pop(&sched->ready_queue)) >= 0) {
        HopTask *task = hop_get_task(&sched->tasks, cur_task_id);
        if (!task || task->state != HOP_TASK_READY) {
            continue;
        }

        task->state = HOP_TASK_RUNNING;
        hop_arch_ctx_swap(&sched->main_ctx, &task->arch_ctx);
        task = hop_get_task(&sched->tasks, cur_task_id);

        switch (task->state) {
            case HOP_TASK_READY:
                hop_tq_push(&sched->ready_queue, cur_task_id);
                break;
            case HOP_TASK_DONE:
                if (task->waiter_id >= 0) {
                    HopTaskId wid = task->waiter_id;
                    HopTask *waiter = hop_get_task(&sched->tasks, wid);
                    if (waiter) {
                        waiter->state = HOP_TASK_READY;
                        hop_tq_push(&sched->ready_queue, wid);
                    }
                } else if (task->detached) {
                    task->state = HOP_TASK_FREE;
                    hop_ft_push(&sched->free_tasks, cur_task_id);
                }
                task->detached = false;
                break;
            case HOP_TASK_RUNNING:
            case HOP_TASK_FREE:
                assert(!"unreachable");
            case HOP_TASK_WAITING:
                break;
        }
    }
}
