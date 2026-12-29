#include "scheduler.h"
#include "panic.h"
#include "os/os.h"
#include "timer.h"
#include <assert.h>
#include <stdlib.h>
#include <stdbool.h>

static void hop_task_entry(HopTaskId task_id, HopScheduler *sched) {
    HopCtx ctx = {
        .sched = sched,
        .task_id = task_id
    };

    HopTask *task = hop_pool_get(&sched->tasks, task_id);
    void *result = task->fn(&ctx, task->arg);

    task = hop_pool_get(&sched->tasks, task_id);
    task->result = result;
    task->state = HOP_TASK_DONE;

    hop_arch_ctx_swap(&task->arch_ctx, &sched->main_ctx);
}

HopScheduler *hop_scheduler_create(void) {
    HopScheduler *sched = calloc(1, sizeof(*sched));
    if (!sched) return NULL;

    sched->tasks.free_head = HOP_INVALID_TASK_ID;
    return sched;
}

void hop_scheduler_destroy(HopScheduler *sched) {
    if (!sched) return;

    hop_timer_destroy(&sched->timer_heap);
    hop_pool_destroy(&sched->tasks);
    free(sched->ready_queue.data);

    free(sched);
}

HopTaskId hop_spawn(HopScheduler *sched, HopTaskFn fn, void *arg) {
    HopTaskId task_id = hop_pool_acquire(&sched->tasks);
    HopTask *task = hop_pool_get(&sched->tasks, task_id);
    if (!task) return HOP_INVALID_TASK_ID;

    void *stack_top = (char *)task->stack + task->stack_size;
    task->state = HOP_TASK_READY;
    task->fn = fn;
    task->arg = arg;
    task->result = NULL;
    task->joiner_id = HOP_INVALID_TASK_ID;
    hop_arch_ctx_init(&task->arch_ctx, stack_top, hop_task_entry, task_id, sched);

    if (!hop_tq_push(&sched->ready_queue, task_id)) {
        hop_pool_release(&sched->tasks, task_id);
        return HOP_INVALID_TASK_ID;
    }

    return task_id;
}

HopTaskId hop_ctx_spawn(HopCtx *ctx, HopTaskFn fn, void *arg) {
    return hop_spawn(ctx->sched, fn, arg);
}

void *hop_join(HopCtx *ctx, HopTaskId task_id) {
    HopScheduler *sched = ctx->sched;
    HopTask *task = hop_pool_get(&sched->tasks, task_id);

    if (!task || task->state == HOP_TASK_FREE) {
        return NULL;
    }

    if (task->joiner_id != HOP_INVALID_TASK_ID || task_id == ctx->task_id) {
        return NULL;
    }

    task->detached = false;

    if (task->state != HOP_TASK_DONE) {
        task->joiner_id = ctx->task_id;
        hop_park(ctx);
        task = hop_pool_get(&sched->tasks, task_id);
        assert(task && task->state == HOP_TASK_DONE && task->joiner_id == ctx->task_id);
    }

    void *result = task->result;
    hop_pool_release(&sched->tasks, task_id);

    return result;
}

void hop_detach(HopCtx *ctx, HopTaskId task_id) {
    HopScheduler *sched = ctx->sched;
    HopTask *task = hop_pool_get(&sched->tasks, task_id);

    if (!task || task->state == HOP_TASK_FREE) {
        return;
    }

    if (task->joiner_id != HOP_INVALID_TASK_ID) return;

    if (task->state == HOP_TASK_DONE) {
        hop_pool_release(&sched->tasks, task_id);
        return;
    }

    task->detached = true;
}

void hop_yield(HopCtx *ctx) {
    HopScheduler *sched = ctx->sched;
    HopTask *task = hop_pool_get(&sched->tasks, ctx->task_id);
    assert(task && task->state == HOP_TASK_RUNNING);

    task->state = HOP_TASK_READY;

    hop_arch_ctx_swap(&task->arch_ctx, &sched->main_ctx);
}

void hop_sleep_until(HopCtx *ctx, HopInstant deadline) {
    if (deadline <= hop_now()) return;
    HopScheduler *sched = ctx->sched;

    HopTimer timer = {
        .deadline = deadline,
        .task_id = ctx->task_id,
    };

    if (!hop_timer_push(&sched->timer_heap, timer)) {
        hop_panic("failed to enqueue sleep timer");
    }

    hop_park(ctx);
}

void hop_sleep(HopCtx *ctx, HopDuration duration) {
    HopInstant now = hop_now();
    HopInstant deadline;

    if (duration >= UINT64_MAX - now) {
        deadline = UINT64_MAX;
    } else {
        deadline = now + duration;
    }

    hop_sleep_until(ctx, deadline);
}

static void hop_requeue(HopScheduler *sched, HopTaskId id, HopTask *task) {
    if (!hop_tq_push(&sched->ready_queue, id)) {
        hop_panic("failed to enqueue runnable task");
    }
    task->state = HOP_TASK_READY;
}

void hop_park(HopCtx *ctx) {
    HopScheduler *sched = ctx->sched;
    HopTask *task = hop_pool_get(&sched->tasks, ctx->task_id);
    assert(task && task->state == HOP_TASK_RUNNING);

    task->state = HOP_TASK_WAITING;
    sched->waiting_count += 1;
    hop_arch_ctx_swap(&task->arch_ctx, &sched->main_ctx);
}

void hop_unpark(HopScheduler *sched, HopTaskId task_id) {
    HopTask *task = hop_pool_get(&sched->tasks, task_id);
    assert(task && task->state == HOP_TASK_WAITING);
    assert(sched->waiting_count > 0);

    hop_requeue(sched, task_id, task);
    sched->waiting_count -= 1;
}

static void hop_wake_expired(HopScheduler *sched) {
    HopInstant now = hop_now();
    HopTimer timer;

    while (hop_timer_peek(&sched->timer_heap, &timer)) {
        if (timer.deadline > now) break;

        hop_timer_pop(&sched->timer_heap, &timer);
        hop_unpark(sched, timer.task_id);
    }
}

static void hop_run_task(HopScheduler *sched, HopTaskId task_id) {
    HopTask *task = hop_pool_get(&sched->tasks, task_id);
    assert(task && task->state == HOP_TASK_READY);

    task->state = HOP_TASK_RUNNING;
    hop_arch_ctx_swap(&sched->main_ctx, &task->arch_ctx);
    task = hop_pool_get(&sched->tasks, task_id);

    switch (task->state) {
        case HOP_TASK_READY:
            hop_requeue(sched, task_id, task);
            break;
        case HOP_TASK_DONE:
            if (task->joiner_id != HOP_INVALID_TASK_ID) {
                hop_unpark(sched, task->joiner_id);
            } else if (task->detached) {
                hop_pool_release(&sched->tasks, task_id);
            }
            break;
        case HOP_TASK_WAITING:
            break;
        default:
            hop_panic("unexpected task state after context switch");
    }
}

void hop_scheduler_run(HopScheduler *sched) {
    for (;;) {
        if (sched->timer_heap.len > 0) {
            hop_wake_expired(sched);
        }

        HopTaskId task_id = hop_tq_pop(&sched->ready_queue);

        if (task_id != HOP_INVALID_TASK_ID) {
            hop_run_task(sched, task_id);
            continue;
        }

        HopTimer timer;

        if (hop_timer_peek(&sched->timer_heap, &timer)) {
            hop_os_sleep_until(timer.deadline);
            continue;
        }

        break;
    }
}
