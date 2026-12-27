#include "wait_queue.h"
#include <assert.h>
#include <stddef.h>

void hop_wait_push(HopWaitQueue *q, HopWaitNode *node) {
    assert(q);
    assert(node);

    node->next = NULL;

    if (!q->head) {
        q->head = q->tail = node;
        return;
    }

    q->tail->next = node;
    q->tail = node;
}

HopWaitNode *hop_wait_pop(HopWaitQueue *q) {
    assert(q);

    if (!q->head) return NULL;

    HopWaitNode *node = q->head;
    q->head = q->head->next;

    if (q->head == NULL) {
        q->tail = NULL;
    }

    node->next = NULL;

    return node;
}

bool hop_wait_empty(const HopWaitQueue *q) {
    return q->head == NULL;
}
