CC ?= cc
CFLAGS ?= -std=c11 -Wall -Wextra -Wpedantic -O2 -g
DEPFLAGS = -MMD -MP

BUILD := build
SRCS := src/scheduler.c src/task_pool.c src/task_queue.c src/wait_queue.c src/channel.c src/timer.c src/os/timer_posix.c \
        src/arch/aarch64_sysv.c src/arch/aarch64_sysv.S src/os/mem_posix.c
OBJS := $(SRCS:%=$(BUILD)/%.o)
LIB := $(BUILD)/libhop.a

EXAMPLES := $(BUILD)/examples/ping_pong $(BUILD)/examples/timer $(BUILD)/examples/channel
TESTS := $(patsubst tests/%.c,$(BUILD)/tests/%,$(wildcard tests/*.c))

.PHONY: all examples test clean
all: $(LIB) examples
examples: $(EXAMPLES)

$(BUILD)/%.c.o: %.c
	@mkdir -p $(dir $@)
	$(CC) -Iinclude $(DEPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD)/%.S.o: %.S
	@mkdir -p $(dir $@)
	$(CC) $(DEPFLAGS) -c $< -o $@

$(LIB): $(OBJS)
	$(AR) rcs $@ $^

$(BUILD)/examples/%: examples/%.c $(LIB)
	@mkdir -p $(dir $@)
	$(CC) -Iinclude $(CFLAGS) $< $(LIB) -o $@

$(BUILD)/tests/%: tests/%.c tests/test.h $(LIB)
	@mkdir -p $(dir $@)
	$(CC) -Iinclude $(CFLAGS) $< $(LIB) -o $@

test: $(TESTS)
	@for t in $(TESTS); do echo "== $$t"; $$t || exit 1; done

clean:
	rm -rf $(BUILD) 

-include $(OBJS:.o=.d)
