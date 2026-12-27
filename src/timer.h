#ifndef HOP_TIMER_H
#define HOP_TIMER_H

#include "hop.h"
#include <stdbool.h>
#include <stddef.h>

typedef struct {
    HopInstant deadline;
    HopTaskId task_id;
} HopTimer;

typedef struct {
    HopTimer *data;
    size_t len;
    size_t cap;
} HopTimerHeap;

bool hop_timer_push(HopTimerHeap *heap, HopTimer timer);
bool hop_timer_pop(HopTimerHeap *heap, HopTimer *out);
bool hop_timer_peek(const HopTimerHeap *heap, HopTimer *out);
void hop_timer_destroy(HopTimerHeap *heap);

#endif // HOP_TIMER_H
