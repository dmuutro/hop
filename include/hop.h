#ifndef HOP_H
#define HOP_H

typedef struct HopScheduler HopScheduler;
typedef struct HopCtx HopCtx;

typedef void* (*HopTaskFn)(HopCtx *ctx, void *arg);
typedef int HopTaskId;

HopScheduler *hop_scheduler_create(void);
void hop_scheduler_destroy(HopScheduler *scheduler);
void hop_scheduler_run(HopScheduler *scheduler);

HopTaskId hop_spawn(HopScheduler *scheduler, HopTaskFn fn, void *arg);

HopTaskId hop_ctx_spawn(HopCtx *ctx, HopTaskFn fn, void *arg);
void *hop_join(HopCtx *ctx, HopTaskId task_id);
void hop_detach(HopCtx *ctx, HopTaskId task_id);
void hop_yield(HopCtx *ctx);

#endif // HOP_H
