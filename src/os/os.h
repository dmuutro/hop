#ifndef HOP_OS_H
#define HOP_OS_H

#include <stddef.h>

void *hop_stack_alloc(size_t size);
void hop_stack_free(void *stack, size_t size);

#endif // HOP_OS_H
