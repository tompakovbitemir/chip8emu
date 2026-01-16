CC := gcc
EXEC := main
BUILD_DIR := ./build
SRC_DIR := ./src
INC_DIR := ./include
LIB_DIR := ./lib

EXEC_PATH := $(BUILD_DIR)/$(EXEC)

SRCS := $(shell find $(SRC_DIR) -name '*.c')
OBJS := $(patsubst $(SRC_DIR)/%.c,$(BUILD_DIR)/%.o,$(SRCS))

CC_FLAGS := -g -DDEBUG -I$(INC_DIR) -L$(LIB_DIR) -lSDL3

.PHONY: all clean run

all: $(EXEC_PATH)

clean:
	-rm $(BUILD_DIR)/*

run: all
	$(EXEC_PATH) "Keypad Test [Hap, 2006].ch8"

$(EXEC_PATH): $(OBJS)
	$(CC) $(CC_FLAGS) $(OBJS) -o $@

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c
	gcc $(CC_FLAGS) -c $< -o $@
