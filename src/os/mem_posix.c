#define _DEFAULT_SOURCE
#include "os.h"

#include <sys/mman.h>
#include <unistd.h>

static size_t hop_page_size(void) {
    static size_t page = 0;
    if (page == 0) {
        long p = sysconf(_SC_PAGESIZE);
        page = (p > 0) ? (size_t)p : 4096;
    }

    return page;
}

static size_t align_up(size_t n, size_t align) {
    return (n + align - 1 ) & ~(align - 1);
}

void *hop_stack_alloc(size_t size) {
    size_t page = hop_page_size();

    size_t stack_bytes = align_up(size, page);
    size_t total_bytes = page + stack_bytes;

    void *base = mmap(NULL, total_bytes, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (base == MAP_FAILED) {
        return NULL;
    }

    if (mprotect(base, page, PROT_NONE) != 0) {
        munmap(base, total_bytes);
        return NULL;
    }

    return (char *)base + page;
}

void hop_stack_free(void *stack, size_t size) {
    if (!stack) return;

    size_t page = hop_page_size();
    void *base = (char *)stack - page;

    munmap(base, size + page);
}
