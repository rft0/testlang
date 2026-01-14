CC=g++

SRC_DIR=src
OBJ_DIR=obj
BIN_DIR=bin

CFLAGS=-Wall -Wextra -g -MMD -MP
LDFLAGS=

rwildcard=$(foreach d,$(wildcard $(1:=/*)),$(call rwildcard,$d,$2) $(filter $(subst *,%,$2),$d))

# SRCS=$(shell find $(SRC_DIR) -name '*.c')
SRCS=$(call rwildcard,$(SRC_DIR),*.cpp)
OBJS=$(patsubst $(SRC_DIR)/%.cpp,$(OBJ_DIR)/%.o,$(SRCS))
DEPS=$(OBJS:.o=.d)

TARGET_NAME := out
TARGET := $(BIN_DIR)/$(TARGET_NAME)

all: $(TARGET)

$(TARGET): $(OBJS) | $(BIN_DIR)
	$(CC) $(LDFLAGS) $^ -o $@

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.cpp
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

$(BIN_DIR) $(OBJ_DIR):
	@mkdir -p $@

dev: all
	./$(TARGET) test.lang

clean:
	rm -rf $(OBJ_DIR)

-include $(DEPS)

.PHONY: all dev clean run