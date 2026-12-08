CC = gcc

CFLAGS = -Wall -Wextra -Wpedantic -g -Iinclude -Iplugins/armv7m
ifeq ($(OS),Windows_NT)
LDFLAGS =
MKDIR_BUILD = if not exist "$(BUILD_DIR)" mkdir "$(BUILD_DIR)"
MKDIR_PLUGIN = if not exist "$(BUILD_DIR)\plugins" mkdir "$(BUILD_DIR)\plugins"
RM_BUILD = if exist "$(BUILD_DIR)" rmdir /s /q "$(BUILD_DIR)"
else
LDFLAGS = -ldl
MKDIR_BUILD = mkdir -p $(BUILD_DIR)
MKDIR_PLUGIN = mkdir -p $(BUILD_DIR)/plugins
RM_BUILD = rm -rf $(BUILD_DIR)
endif

BUILD_DIR = build

SRC = src/asmtool.c src/plugin_loader.c
OBJ = $(SRC:src/%.c=$(BUILD_DIR)/%.o)

PLUGIN_SRC = plugins/armv7m/armv7m.c plugins/armv7m/instruction_classes.c
PLUGIN_OUT = $(BUILD_DIR)/plugins/armv7m.so

TEST_SRC = plugins/armv7m/tests/test_classify.c
TEST_OBJ = $(BUILD_DIR)/test_classify.o
TEST_TARGET = $(BUILD_DIR)/test_runner

TARGET = $(BUILD_DIR)/asmtool

.PHONY: all clean run test

all: $(TARGET) $(PLUGIN_OUT)

$(TARGET): $(OBJ)
	$(CC) $(OBJ) -o $@ $(LDFLAGS)

$(BUILD_DIR)/%.o: src/%.c
	$(MKDIR_BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(PLUGIN_OUT): $(PLUGIN_SRC)
	$(MKDIR_PLUGIN)
	$(CC) $(CFLAGS) -shared -fPIC $^ -o $@

$(BUILD_DIR)/test_classify.o: plugins/armv7m/tests/test_classify.c
	$(MKDIR_BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

run: all
	./$(TARGET) ./$(PLUGIN_OUT) encode examples/classes.txt $(BUILD_DIR)/encoded.txt
	./$(TARGET) ./$(PLUGIN_OUT) decode $(BUILD_DIR)/encoded.txt $(BUILD_DIR)/decoded.txt

clean:
	$(RM_BUILD)

test: $(TEST_OBJ)
	$(CC) $(CFLAGS) $(TEST_OBJ) $(PLUGIN_SRC) -o $(TEST_TARGET)
	./$(TEST_TARGET)
