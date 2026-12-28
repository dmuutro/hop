#include "timer.h"
#include <stdlib.h>

static inline size_t heap_parent(size_t i) {
    return (i - 1) / 2;
}

static inline size_t heap_left_child(size_t i) {
    return i * 2 + 1;
}

static inline size_t heap_right_child(size_t i) {
    return i * 2 + 2;
}

static bool timer_less(const HopTimer *a, const HopTimer *b) {
    if (a->deadline != b->deadline) {
        return a->deadline < b->deadline;
    }

    return a->seq < b->seq;
}

static bool hop_timer_grow(HopTimerHeap *heap) {
    size_t new_cap = heap->cap ? heap->cap * 2 : 64;

    HopTimer *new_data = realloc(heap->data, new_cap * sizeof(*heap->data));
    if (!new_data) return false;

    heap->data = new_data;
    heap->cap = new_cap;
    return true;
}

static void hop_timer_swap(HopTimer *a, HopTimer *b) {
    HopTimer tmp = *a;
    *a = *b;
    *b = tmp;
}

static void hop_timer_sift_up(HopTimerHeap *heap, size_t i) {
    while (i > 0) {
        size_t parent = heap_parent(i);

        if (timer_less(&heap->data[parent], &heap->data[i])) {
            break;
        }

        hop_timer_swap(&heap->data[parent], &heap->data[i]);
        i = parent;
    }
}

static void hop_timer_sift_down(HopTimerHeap *heap, size_t i) {
    while (true) {
        size_t left = heap_left_child(i);
        size_t right = heap_right_child(i);

        size_t smallest = i;

        if (left < heap->len && timer_less(&heap->data[left], &heap->data[smallest])) {
            smallest = left;
        }

        if (right < heap->len && timer_less(&heap->data[right], &heap->data[smallest])) {
            smallest = right;
        }

        if (smallest == i) break;

        hop_timer_swap(&heap->data[i], &heap->data[smallest]);

        i = smallest;
    }
}

bool hop_timer_push(HopTimerHeap *heap, HopTimer timer) {
    if (heap->len >= heap->cap) {
        if(!hop_timer_grow(heap)) return false;
    }

    timer.seq = heap->next_seq;
    heap->next_seq += 1;

    heap->data[heap->len] = timer;
    heap->len += 1;

    hop_timer_sift_up(heap, heap->len - 1);

    return true;
}

bool hop_timer_pop(HopTimerHeap *heap, HopTimer *out) {
    if (heap->len == 0) return false;

    *out = heap->data[0];
    heap->len -= 1;

    if (heap->len > 0) {
        heap->data[0] = heap->data[heap->len];
        hop_timer_sift_down(heap, 0);
    }

    return true;
}

bool hop_timer_peek(const HopTimerHeap *heap, HopTimer *out) {
    if (heap->len == 0) return false;

    *out = heap->data[0];

    return true;
}

void hop_timer_destroy(HopTimerHeap *heap) {
    if (!heap) return;

    free(heap->data);
}
