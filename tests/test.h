#ifndef HOP_TEST_H
#define HOP_TEST_H

#include "hop.h"

#include <stdint.h>
#include <stdio.h>

#define V(x) ((void *)(intptr_t)(x))
#define I(p) ((intptr_t)(p))

static int hop_test_failures;

#define CHECK(cond)                                                          \
    do {                                                                     \
        if (!(cond)) {                                                       \
            fprintf(stderr, "  %s:%d: CHECK failed: %s\n",                   \
                    __FILE__, __LINE__, #cond);                              \
            hop_test_failures++;                                             \
        }                                                                    \
    } while (0)

typedef void (*HopTestFn)(HopCtx *ctx);

static HopTestFn hop_test_fn;
static int hop_test_root_done;

static void *hop_test_root(HopCtx *ctx, void *arg) {
    (void)arg;
    hop_test_fn(ctx);
    hop_test_root_done = 1;
    return NULL;
}

static void hop_test_run(const char *name, HopTestFn fn) {
    int before = hop_test_failures;

    HopScheduler *sched = hop_scheduler_create();
    if (!sched) {
        fprintf(stderr, "  hop_scheduler_create failed\n");
        hop_test_failures++;
    } else {
        hop_test_fn = fn;
        hop_test_root_done = 0;
        CHECK(hop_spawn(sched, hop_test_root, NULL) >= 0);
        hop_scheduler_run(sched);
        hop_scheduler_destroy(sched);

        if (!hop_test_root_done) {
            fprintf(stderr, "  root task never finished (a task hung)\n");
            hop_test_failures++;
        }
    }

    printf("%s %s\n", hop_test_failures == before ? "ok  " : "FAIL", name);
}

#define RUN(fn) hop_test_run(#fn, fn)
#define TEST_RESULT() (hop_test_failures ? 1 : 0)

static inline void *task_return_arg(HopCtx *ctx, void *arg) {
    (void)ctx;
    return arg;
}

static inline void *task_yield_then_return_arg(HopCtx *ctx, void *arg) {
    hop_yield(ctx);
    hop_yield(ctx);
    return arg;
}

#endif // HOP_TEST_H
