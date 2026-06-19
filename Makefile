CC = gcc

CFLAGS = -Wall -Wextra -Wpedantic -g -Iinclude
LDFLAGS = -ldl

BUILD_DIR = build

SRC = src/asmtool.c src/plugin_loader.c
OBJ = $(SRC:src/%.c=$(BUILD_DIR)/%.o)

PLUGIN_SRC = plugins/armv7m/armv7m.c
PLUGIN_OUT = $(BUILD_DIR)/plugins/armv7m.so

TARGET = $(BUILD_DIR)/asmtool

.PHONY: all clean run

all: $(TARGET) $(PLUGIN_OUT)

$(TARGET): $(OBJ)
	$(CC) $(OBJ) -o $@ $(LDFLAGS)

$(BUILD_DIR)/%.o: src/%.c
	mkdir -p $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(PLUGIN_OUT): $(PLUGIN_SRC)
	mkdir -p $(BUILD_DIR)
	$(CC) $(CFLAGS) -shared -fPIC $< -o $@

run: all
	./$(TARGET) ./$(PLUGIN_OUT)

clean:
	rm -rf $(BUILD_DIR)
