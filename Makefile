CC := gcc
EXEC := main
BUILD_DIR := ./build
SRC_DIR := ./src

EXEC_PATH := $(BUILD_DIR)/$(EXEC)

SRCS := $(shell find $(SRC_DIR) -name '*.c')
OBJS := $(patsubst $(SRC_DIR)/%.c,$(BUILD_DIR)/%.o,$(SRCS))

CC_FLAGS := -lSDL3

.PHONY: all clean run debug release

all: $(EXEC_PATH)

clean:
	-rm $(BUILD_DIR)/*

run: all
	$(EXEC_PATH) "Keypad Test [Hap, 2006].ch8"

release: CC_FLAGS += -O2
release: all
debug: CC_FLAGS += -g -O0 -DDEBUG
debug: all

$(EXEC_PATH): $(OBJS)
	$(CC) $(CC_FLAGS) $(OBJS) -o $@

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c
	gcc $(CC_FLAGS) -c $< -o $@
