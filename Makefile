CC = gcc

CFLAGS = -Wall -Wextra -Wpedantic -g -Iinclude -Iplugins/armv7m
DEFINITION_OBJ = $(BUILD_DIR)/instruction_definition.o
LDFLAGS = -ldl
MKDIR_BUILD = mkdir -p $(BUILD_DIR)
MKDIR_PLUGIN = mkdir -p $(BUILD_DIR)/plugins
RM_BUILD = rm -rf $(BUILD_DIR)
COPY_MANIFEST = cp plugins/armv7m/armv7m.plugin $(BUILD_DIR)/plugins/armv7m.plugin

BUILD_DIR = build

SRC = src/asmtool.c src/plugin_loader.c
OBJ = $(SRC:src/%.c=$(BUILD_DIR)/%.o)

PLUGIN_SRC = plugins/armv7m/armv7m.c
PLUGIN_OUT = $(BUILD_DIR)/plugins/armv7m.so
EXAMPLE_PLUGIN_SRC = plugins/example32/example32.c
EXAMPLE_PLUGIN_OUT = $(BUILD_DIR)/plugins/example32.so

TARGET = $(BUILD_DIR)/asmtool

.PHONY: all clean run test sanitize

all: $(TARGET) $(PLUGIN_OUT) $(EXAMPLE_PLUGIN_OUT)

$(TARGET): $(OBJ)
	$(CC) $(OBJ) -o $@ $(LDFLAGS)

$(BUILD_DIR)/%.o: src/%.c
	$(MKDIR_BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(DEFINITION_OBJ): src/instruction_definition.c include/instruction_definition.h
	$(MKDIR_BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(PLUGIN_OUT): $(PLUGIN_SRC) src/instruction_definition.c include/instruction_definition.h
	$(MKDIR_PLUGIN)
	$(CC) $(CFLAGS) -shared -fPIC $(PLUGIN_SRC) src/instruction_definition.c -o $@
	$(COPY_MANIFEST)

$(EXAMPLE_PLUGIN_OUT): $(EXAMPLE_PLUGIN_SRC) src/instruction_definition.c include/instruction_definition.h
	$(MKDIR_PLUGIN)
	$(CC) $(CFLAGS) -shared -fPIC $(EXAMPLE_PLUGIN_SRC) src/instruction_definition.c -o $@
	cp plugins/example32/example32.plugin $(BUILD_DIR)/plugins/example32.plugin

run: all
	./$(TARGET) ./$(PLUGIN_OUT) encode examples/armv7m.s $(BUILD_DIR)/armv7m.bin
	./$(TARGET) ./$(PLUGIN_OUT) decode $(BUILD_DIR)/armv7m.bin $(BUILD_DIR)/armv7m.dis.s

test: all
	./$(TARGET) --help
	./$(TARGET) --version
	./$(TARGET) --list-plugins $(BUILD_DIR)/plugins

sanitize: CFLAGS += -fsanitize=address,undefined -fno-omit-frame-pointer
sanitize: LDFLAGS += -fsanitize=address,undefined
sanitize: clean all

clean:
	$(RM_BUILD)

