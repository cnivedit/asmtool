# asmtool

A plugin-based assembler/disassembler framework written in C.

The project is designed to explore object-oriented programming concepts in C through the use of interfaces, function pointers, shared libraries, and runtime plugin loading. Instruction set architectures (ISAs) are implemented as dynamically loaded plugins, allowing support for new architectures without recompiling the core application.

The project demonstrates inheritance-like behaviour through struct composition, where specialised ISA implementations can embed a common base structure and be treated as the base type through upcasting. Polymorphism is achieved through function pointer tables that define a common interface for all ISA implementations, allowing the core application to interact with different architectures through the same API. Abstraction is provided by programming against the interface rather than concrete implementations, enabling the core application to remain independent of any specific ISA.

## Features

* Runtime plugin loading using shared libraries (`.so`)
* ISA-independent core application
* Plugin-defined instruction encoding and decoding interfaces
* Extensible architecture for supporting multiple instruction sets
* Built using standard C and POSIX dynamic loading APIs

## Project Structure

```text
asmtool/
├── include/
│   ├── plugin.h
│   └── plugin_loader.h
├── src/
│   ├── asmtool.c
│   └── plugin_loader.c
├── plugins/
│   └── armv7m/
│       └── armv7m.c
├── build/
├── Makefile
└── README.md
```

## Architecture

The core executable is intentionally unaware of any specific instruction set.

Instead, ISA implementations are compiled as shared libraries and loaded at runtime.

```text
asmtool
    │
    ▼
plugin_loader
    │
    ▼
armv7m.so
    │
    ▼
ISAPlugin Interface
```

Each plugin exports a `get_plugin()` function that returns a pointer to an `ISAPlugin` structure.

```c
typedef struct {
    const char *name;

    int (*decode)(
        uint32_t instruction,
        char *output
    );

    int (*encode)(
        const char *assembly,
        uint32_t *instruction
    );
} ISAPlugin;
```

This enables the core application to interact with any ISA implementation through a common interface.

## Building

Build the executable and plugins:

```bash
make
```

Clean build artifacts:

```bash
make clean
```

## Running

Run the application with a plugin:

```bash
./build/asmtool ./build/plugins/armv7m.so
```

## Learning Objectives

This project serves as an exploration of:

* Object-oriented programming techniques in C
* Function pointer-based polymorphism
* Dynamic loading with `dlopen()` and `dlsym()`
* Shared library development
* Plugin architecture design
* Instruction set encoding and decoding

## Roadmap

* [x] Runtime plugin loading
* [x] Plugin interface definition
* [ ] ARMv7-M instruction decoding
* [ ] ARMv7-M instruction encoding
* [ ] Plugin discovery and registration
* [ ] Multiple ISA support
* [ ] Automatic plugin loading from a plugin directory
* [ ] Instruction metadata system
* [ ] Interactive command-line interface
* [ ] Binary file disassembly support
