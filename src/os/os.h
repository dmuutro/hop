#ifndef HOP_OS_H
#define HOP_OS_H

#include "hop.h"

#include <stddef.h>

void *hop_stack_alloc(size_t size);
void hop_stack_free(void *stack, size_t size);

void hop_os_sleep_until(HopInstant deadline);

#endif // HOP_OS_H
