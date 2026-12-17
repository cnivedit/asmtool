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
│   ├── plugin_loader.h
│   └── instruction_definition.h
├── src/
│   ├── asmtool.c
│   ├── plugin_loader.c
│   └── instruction_definition.c
├── plugins/
│   └── armv7m/
│       ├── armv7m.c
│       ├── armv7m.def
│       └── armv7m.plugin
├── docs/
│   └── custom-architecture-plugin.md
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
#include <stdint.h>
#include <stdio.h>

typedef struct {
    uint32_t abi_version;
    const char *name;
    const char *architecture;
    const char *description;
    const char *assembly_syntax;
    const char *binary_format;
    const char *endianness;
    uint32_t address_bits;
    uint32_t instruction_alignment;
} ISAPluginInfo;

typedef struct {
    ISAPluginInfo info;
    int (*decode)(FILE *input, FILE *output);
    int (*encode)(FILE *input, FILE *output);
} ISAPlugin;
```

This enables the core application to interact with any ISA implementation through a common interface.

Plugins declare their metadata both in their `ISAPlugin` export and in an
optional key/value `.plugin` manifest. A manifest is discovery data for the
core; its `name` is used for `--plugin`, `architecture` is descriptive,
`description` explains the backend, and `library` names the shared object
relative to the manifest:

```text
name=armv7m
architecture=ARMv7-M Cortex-M3
description=Dependency-free declarative Thumb prototype
library=armv7m.so
abi_version=1
assembly_syntax=asmtool instruction definition syntax
binary_format=raw little-endian Thumb bytes
endianness=little
address_bits=32
instruction_alignment=2
```

The plugin ABI starts at version 1. Plugins returning a different
`info.abi_version` are rejected by the core.

## Instruction Definition Format

Microarchitecture creators can describe standard instructions in a text
definition file such as [plugins/armv7m/armv7m.def](./plugins/armv7m/armv7m.def).
The same parser and engine are available to custom plugins:

```text
[isa Example32]
endianness=little
address_bits=32
instruction_alignment=4

[instruction add]
mnemonic=add
class=ALU_REG
width=32
syntax=add $rd, $rn, $rm
match=0xfc000000/0x80000000
field=rd,25:21,register
field=rn,20:16,register
field=rm,15:11,register
```

An instruction section defines:

- `mnemonic` and assembly syntax
- Instruction class name
- Encoded width
- A match mask and value
- Operand fields and their bit ranges
- Operand kinds such as `fixed`, `register`, `immediate`, or `pc_relative`

The shared engine validates all source lines or binary words against the
declaration table. If every item is supported declaratively, it performs
encoding or decoding directly. If an item is not declared, the operation fails
and reports that the instruction is not in the definition file.

See [Custom Architecture Plugin Guide](./docs/custom-architecture-plugin.md)
for the complete setup, definition syntax, build steps, testing strategy,
limitations, and example plugin layout.

The ARMv7-M plugin is a dependency-free Cortex-M3 Thumb prototype. Common
16-bit immediate arithmetic, register arithmetic, comparisons, shifts,
bitwise operations, branches, `bx`, `nop`, breakpoints, and push/pop forms are
defined declaratively in
[plugins/armv7m/armv7m.def](./plugins/armv7m/armv7m.def). It uses only the C
standard library and the shared definition engine. Instructions not listed in
the definition file are rejected, which makes the prototype cover the same
interface as a custom architecture definition.

## Current Prototype Limitations

`asmtool` is currently an educational prototype and is not yet a drop-in
replacement for a production assembler or disassembler. In particular:

* The ARMv7-M backend supports only the instructions listed in its definition
  file; it is not a complete ARMv7-M or Thumb-2 implementation.
* Assembly input is line-oriented. The current syntax supports one instruction
  per line, comma-separated operands, and basic local labels, but does not
  provide a complete assembler grammar.
* Directives, sections, data emission, macros, conditional assembly, and
  include files are not supported.
* Labels are resolved within one input stream. External symbols, separate
  compilation, object files, and linker relocation records are not supported.
* PC-relative branches have prototype range and alignment checks, but there is
  no general relocation model for unresolved symbols.
* Some operand forms are intentionally simplified or unavailable, including
  register lists, aliases, architectural constraints, and many variable-width
  instructions.
* Disassembly starts at address zero and emits one instruction per line. It
  does not recover symbols, sections, source mappings, or data regions.
* The declarative definition format uses fixed-size in-memory limits and is
  still a prototype format rather than a versioned public specification.
* Plugin loading uses a small ABI with encode/decode stream callbacks. Plugin
  lifecycle hooks, capability negotiation, thread-safety guarantees, and ABI
  compatibility shims are not yet provided.
* Diagnostics are functional but not yet comparable to mature toolchains in
  source locations, recovery, and error detail.

The project is therefore best suited for experimenting with instruction
encoding, decoding, declarative ISA descriptions, and runtime plugin design.

## Building

Build the executable and plugin:

```bash
make
```

Clean build artifacts:

```bash
make clean
```

## Running

Assemble a source file to a raw binary:

```bash
./build/asmtool ./build/plugins/armv7m.so encode input.s output.bin
```

Disassemble a raw binary to assembly text:

```bash
./build/asmtool ./build/plugins/armv7m.so decode input.bin output.s
```

The prototype source format is line-oriented: one declared instruction per line,
with operands separated by commas. It supports declarative register files,
simple local labels, basic PC-relative branches, and signed/scaled immediate
field kinds. Directives, relocations, and many variable-width instructions are
not fully supported. Disassembly begins at address zero and emits one
instruction per line.

Run the bundled assembly/disassembly example:

```bash
make run
```

List discovered plugins or select one by manifest name:

```bash
./build/asmtool --list-plugins build/plugins
./build/asmtool --plugin armv7m encode input.s output.bin
./build/asmtool --plugin armv7m decode input.bin output.s
```

It assembles [examples/armv7m.s](./examples/armv7m.s) to
`build/armv7m.bin`, then writes the disassembly to `build/armv7m.dis.s`.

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
* [x] Dependency-free declarative ARMv7-M prototype
* [x] Plugin discovery and metadata manifests
* [ ] Multiple ISA support
* [ ] Automatic plugin loading from a plugin directory
* [ ] Complete instruction metadata and label/relocation support
* [ ] Interactive command-line interface
* [x] Binary file disassembly support
* [x] Stdin/stdout streaming and CLI version/help output
* [x] Sanitizer and CI test targets
* [x] Second reference architecture plugin
* [x] Basic PC-relative range validation
