#ifndef HOP_WAIT_QUEUE_H
#define HOP_WAIT_QUEUE_H

#include "hop.h"
#include <stdbool.h>

typedef struct HopWaitNode {
    struct HopWaitNode *next;
    HopTaskId task_id;
} HopWaitNode;

typedef struct {
    HopWaitNode *head;
    HopWaitNode *tail;
} HopWaitQueue;

void hop_wait_push(HopWaitQueue *q, HopWaitNode *node);
HopWaitNode *hop_wait_pop(HopWaitQueue *q);
bool hop_wait_empty(const HopWaitQueue *q);

#endif // HOP_WAIT_QUEUE_H
