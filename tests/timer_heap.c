#include "test.h"
#include "../src/timer.h"

static void empty_and_single_timer(HopCtx *ctx) {
    (void)ctx;
    HopTimerHeap heap = {0};
    HopTimer timer = {0};
    CHECK(!hop_timer_peek(&heap, &timer));
    CHECK(!hop_timer_pop(&heap, &timer));

    CHECK(hop_timer_push(&heap, (HopTimer){ .deadline = UINT64_MAX, .task_id = 7 }));
    CHECK(hop_timer_peek(&heap, &timer));
    CHECK(timer.deadline == UINT64_MAX && timer.task_id == 7);
    CHECK(hop_timer_pop(&heap, &timer));
    CHECK(!hop_timer_pop(&heap, &timer));
    hop_timer_destroy(&heap);
}

static void heap_growth_and_duplicate_deadlines(HopCtx *ctx) {
    (void)ctx;
    enum { count = 512 };
    HopTimerHeap heap = {0};
    bool seen[count] = {false};
    HopTimer prev = {0};

    // Four timers per deadline, inserted out of order across multiple resizes.
    for (int i = 0; i < count; ++i) {
        CHECK(hop_timer_push(&heap, (HopTimer){ .deadline = (i * 73u) % 128, .task_id = i }));
    }

    for (int i = 0; i < count; ++i) {
        HopTimer first = {0}, popped = {0};
        CHECK(hop_timer_peek(&heap, &first));
        CHECK(hop_timer_pop(&heap, &popped));
        CHECK(first.task_id == popped.task_id && first.deadline == popped.deadline);
        CHECK(popped.deadline == (HopInstant)i / 4);

        int id = popped.task_id;
        CHECK(id >= 0 && id < count);
        if (id < 0 || id >= count) break;
        CHECK(!seen[id]);
        seen[id] = true;
        CHECK(popped.deadline == (id * 73u) % 128);

        if (i > 0 && popped.deadline == prev.deadline) {
            CHECK(popped.task_id > prev.task_id);
        }
        prev = popped;
    }
    CHECK(heap.len == 0);
    hop_timer_destroy(&heap);
}

int main(void) {
    RUN(empty_and_single_timer);
    RUN(heap_growth_and_duplicate_deadlines);
    return TEST_RESULT();
}
