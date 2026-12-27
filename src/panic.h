#ifndef HOP_PANIC_H
#define HOP_PANIC_H

#include <stdio.h>
#include <stdlib.h>

static inline _Noreturn void hop_panic(const char *message) {
    fprintf(stderr, "hop: fatal: %s\n", message);
    abort();
}

#endif
