CC = gcc

CFLAGS = -Wall -Wextra -Wpedantic -g -Iinclude -Iplugins/armv7m
DEFINITION_OBJ = $(BUILD_DIR)/instruction_definition.o
ifeq ($(OS),Windows_NT)
LDFLAGS =
MKDIR_BUILD = if not exist "$(BUILD_DIR)" mkdir "$(BUILD_DIR)"
MKDIR_PLUGIN = if not exist "$(BUILD_DIR)\plugins" mkdir "$(BUILD_DIR)\plugins"
RM_BUILD = if exist "$(BUILD_DIR)" rmdir /s /q "$(BUILD_DIR)"
COPY_MANIFEST = copy /y "plugins\armv7m\armv7m.plugin" "$(BUILD_DIR)\plugins\armv7m.plugin" >nul
else
LDFLAGS = -ldl
MKDIR_BUILD = mkdir -p $(BUILD_DIR)
MKDIR_PLUGIN = mkdir -p $(BUILD_DIR)/plugins
RM_BUILD = rm -rf $(BUILD_DIR)
COPY_MANIFEST = cp plugins/armv7m/armv7m.plugin $(BUILD_DIR)/plugins/armv7m.plugin
endif

BUILD_DIR = build

SRC = src/asmtool.c src/plugin_loader.c
OBJ = $(SRC:src/%.c=$(BUILD_DIR)/%.o)

PLUGIN_SRC = plugins/armv7m/armv7m.c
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

$(DEFINITION_OBJ): src/instruction_definition.c include/instruction_definition.h
	$(MKDIR_BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(PLUGIN_OUT): $(PLUGIN_SRC)
	$(MKDIR_PLUGIN)
	$(CC) $(CFLAGS) -shared -fPIC $^ src/instruction_definition.c -o $@
	$(COPY_MANIFEST)

$(BUILD_DIR)/test_classify.o: plugins/armv7m/tests/test_classify.c
	$(MKDIR_BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

run: all
	./$(TARGET) ./$(PLUGIN_OUT) encode examples/armv7m.s $(BUILD_DIR)/armv7m.bin
	./$(TARGET) ./$(PLUGIN_OUT) decode $(BUILD_DIR)/armv7m.bin $(BUILD_DIR)/armv7m.dis.s

clean:
	$(RM_BUILD)

test: $(TEST_OBJ)
	$(CC) $(CFLAGS) $(TEST_OBJ) $(PLUGIN_SRC) plugins/armv7m/instruction_classes.c src/instruction_definition.c -o $(TEST_TARGET)
	./$(TEST_TARGET)
