#ifndef HOP_H
#define HOP_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct HopScheduler HopScheduler;
typedef struct HopCtx HopCtx;

typedef void* (*HopTaskFn)(HopCtx *ctx, void *arg);
typedef int HopTaskId;

#define HOP_INVALID_TASK_ID (-1)

HopScheduler *hop_scheduler_create(void);
void hop_scheduler_destroy(HopScheduler *scheduler);
void hop_scheduler_run(HopScheduler *scheduler);
HopTaskId hop_spawn(HopScheduler *scheduler, HopTaskFn fn, void *arg);

HopTaskId hop_ctx_spawn(HopCtx *ctx, HopTaskFn fn, void *arg);
void *hop_join(HopCtx *ctx, HopTaskId task_id);
void hop_detach(HopCtx *ctx, HopTaskId task_id);
void hop_yield(HopCtx *ctx);

typedef uint64_t HopDuration; // nanoseconds
typedef uint64_t HopInstant; // monotonic timestamp in nanoseconds

HopInstant hop_now(void);
void hop_sleep_until(HopCtx *ctx, HopInstant deadline);
void hop_sleep(HopCtx *ctx, HopDuration duration);

static inline HopDuration hop_nanos(uint64_t ns) {
    return ns;
}

static inline HopDuration hop_micros(uint64_t us) {
    return us * 1000;
}

static inline HopDuration hop_millis(uint64_t ms) {
    return ms * 1000 * 1000;
}

static inline HopDuration hop_secs(uint64_t s) {
    return s * 1000 * 1000 * 1000;
}

typedef struct HopChannel HopChannel;

HopChannel *hop_ch_create(size_t elem_size);
void hop_ch_destroy(HopChannel *ch);

bool hop_ch_send(HopCtx *ctx, HopChannel *ch, const void *data);
bool hop_ch_recv(HopCtx *ctx, HopChannel *ch, void *out);

void hop_ch_close(HopCtx *ctx, HopChannel *ch);


#endif // HOP_H
