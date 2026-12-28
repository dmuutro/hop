#ifndef HOP_CHANNEL_H
#define HOP_CHANNEL_H

#include "wait_queue.h"

struct HopChannel {
    size_t elem_size;

    HopWaitQueue senders;
    HopWaitQueue receivers;
    bool closed;
};

typedef struct {
    HopWaitNode node;
    union {
        const void *src;
        void *dst;
    };

    bool success;
} HopChannelWaiter;

#endif // HOP_CHANNEL_H
