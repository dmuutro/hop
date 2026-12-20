CC ?= cc
CFLAGS ?= -std=c11 -Wall -Wextra -Wpedantic -O2 -g
DEPFLAGS = -MMD -MP

BUILD := build
SRCS := src/scheduler.c src/arch/aarch64_sysv.c src/arch/aarch64_sysv.S src/os/mem_posix.c
OBJS := $(SRCS:%=$(BUILD)/%.o)
LIB := $(BUILD)/libhop.a

EXAMPLES := $(BUILD)/examples/ping_pong

.PHONY: all examples clean
all: $(LIB) examples
examples: $(EXAMPLES)

$(BUILD)/%.c.o: %.c
	@mkdir -p $(dir $@)
	$(CC) -Iinclude $(DEPFLAGS) -c $< -o $@

$(BUILD)/%.S.o: %.S
	@mkdir -p $(dir $@)
	$(CC) $(DEPFLAGS) -c $< -o $@

$(LIB): $(OBJS)
	$(AR) rcs $@ $^

$(BUILD)/examples/%: examples/%.c $(LIB)
	@mkdir -p $(dir $@)
	$(CC) -Iinclude $(CFLAGS) $< $(LIB) -o $@

clean:
	rm -rf $(BUILD) 

-include $(OBJS:.o=.d)
