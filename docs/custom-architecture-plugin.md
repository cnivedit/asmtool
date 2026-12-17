# Creating an asmtool Architecture Plugin

This guide explains how to add a new microarchitecture to asmtool using the
dependency-free declarative instruction engine.

## 1. What a Plugin Provides

A plugin is a dynamically loaded shared library that exports a `get_plugin`
symbol. The library returns an `ISAPlugin` structure containing:

- ABI and architecture metadata
- An `encode(FILE *input, FILE *output)` callback
- A `decode(FILE *input, FILE *output)` callback

Encoding is responsible for converting source text to raw machine bytes.
Decoding is responsible for converting raw machine bytes back to assembly text.
Both callbacks use streams, so plugins do not need to use the core application's
command-line argument format internally.

The core does not infer architecture behavior. It loads the plugin, checks the
ABI version, opens the input/output files, and calls the appropriate callback.

## 2. Recommended Directory Layout

Create a directory for every architecture:

```text
plugins/
└── example32/
    ├── example32.c
    ├── example32.def
    └── example32.plugin
```

Use these roles:

- `example32.c`: plugin entry point and optional custom behavior
- `example32.def`: declarative registers-independent instruction definitions
- `example32.plugin`: discovery manifest copied into `build/plugins`

The `.def` file is the best starting point. It is portable to all plugins
because it is processed by the shared `instruction_definition.c` engine.

## 3. Define Architecture Metadata

### Shared plugin metadata

The plugin returns metadata in `include/plugin.h`:

```c
static ISAPlugin plugin = {
    .info = {
        .abi_version = ASMTOOL_PLUGIN_ABI_VERSION,
        .name = "example32",
        .architecture = "Example 32",
        .description = "Dependency-free 32-bit example architecture",
        .assembly_syntax = "asmtool line-oriented syntax",
        .binary_format = "raw little-endian machine words",
        .endianness = "little",
        .address_bits = 32,
        .instruction_alignment = 4
    },
    .encode = encode,
    .decode = decode
};

ISAPlugin *get_plugin(void)
{
    return &plugin;
}
```

Supported metadata fields are:

| Field | Meaning |
|---|---|
| `abi_version` | Must equal `ASMTOOL_PLUGIN_ABI_VERSION` |
| `name` | Stable plugin name used by `--plugin` |
| `architecture` | Human-readable architecture name |
| `description` | Short plugin description |
| `assembly_syntax` | Syntax name or short description |
| `binary_format` | Output binary format |
| `endianness` | `little` or `big` |
| `address_bits` | Address width |
| `instruction_alignment` | Default word granularity in bytes |

### Discovery manifest

Add `plugins/example32/example32.plugin`:

```text
name=example32
architecture=Example 32
description=Dependency-free 32-bit example architecture
library=example32.so
abi_version=1
assembly_syntax=asmtool line-oriented syntax
binary_format=raw little-endian machine words
endianness=little
address_bits=32
instruction_alignment=4
```

`name` is used for name-based discovery. `library` is resolved relative to the
manifest unless it is an absolute or otherwise explicit path.

## 4. Create the Instruction Definition

Create `plugins/example32/example32.def`:

```text
[isa Example32]
endianness=little
address_bits=32
instruction_alignment=4

[register r0]
index=0
[register r1]
index=1

[instruction add]
mnemonic=add
class=ALU_REG
width=32
syntax=add $rd, $rn, $rm
match=0xfc000000/0x80000000
field=rd,25:21,register
field=rn,20:16,register
field=rm,15:11,register

[instruction load]
mnemonic=lw
class=LOAD_STORE
width=32
syntax=lw $rt, $base, $imm
match=0xfc000000/0x8c000000
field=rt,20:16,register
field=base,25:21,register
field=imm,15:0,immediate
```

### ISA section

```text
[isa <name>]
```

Required or recommended fields:

| Key | Meaning |
|---|---|
| `endianness` | `little` or `big` |
| `address_bits` | Address width in bits |
| `instruction_alignment` | Bytes read/written as one prototype word |

### Instruction section

```text
[instruction <name>]
```

| Key | Meaning |
|---|---|
| `mnemonic` | Assembly mnemonic |
| `class` | Logical instruction class |
| `width` | Encoded instruction width in bits |
| `syntax` | Intended assembly syntax for documentation |
| `match` | `mask/value` used to identify the instruction |
| `field` | Operand field mapping |

The match pattern format is:

```text
match=<mask>/<value>
```

Both values accept C-style numeric bases, such as:

```text
match=0xfc000000/0x80000000
match=0b11111100000000000000000000000000/0b10000000000000000000000000000000
```

## 5. Define Bit Fields

A field is declared as:

```text
field=<name>,<high>:<low>,<kind>
```

For example:

```text
field=rd,25:21,register
field=imm,15:0,immediate
```

Supported prototype kinds are:

| Kind | Current behavior |
|---|---|
| `fixed` | Uses the fixed match encoding |
| `register` | Parses or emits `r0` through `r12`, `sp`, `lr`, and `pc` |
| `immediate` | Parses or emits an unsigned numeric immediate |
| `signed_immediate` | Parses or emits a signed immediate |
| `scaled_immediate=N` | Parses multiples of `N` and emits the scaled value |
| `pc_relative` | Reserved; not fully implemented by the prototype engine |
| `subfield` | Reserved; not fully implemented by the prototype engine |

The order of `field=` entries determines operand order during encoding.

Encoding currently reads one instruction per line and operands separated by
commas. Disassembly emits fields in definition order.

Examples:

```text
add r1, r2, r3
lw r4, r5, #12
```

For architectural register names, the prototype currently recognizes generic
names plus:

```text
r0 ... r12
sp
lr
pc
```

Custom register names should be added in the plugin or by extending the shared
register parser once a microarchitecture-specific register definition file
exists.

## 6. Implement the Plugin Entry Point

Use the instruction-definition engine in `example32.c`:

```c
#include "instruction_definition.h"
#include "plugin.h"

static const char *definition_path(void)
{
    const char *path = getenv("EXAMPLE32_DEFINITION");
    return path != NULL && *path != '\0'
        ? path
        : "plugins/example32/example32.def";
}

static int encode(FILE *input, FILE *output)
{
    ISADefinition definition;
    if (isa_load_definition(definition_path(), &definition) != 0) {
        fprintf(stderr, "Could not load Example32 definition\n");
        return -1;
    }

    int result = isa_encode(&definition, input, output);
    if (result == -2) {
        fprintf(stderr, "Instruction is not defined in example32.def\n");
    } else if (result == -1) {
        fprintf(stderr, "Could not encode Example32 instruction\n");
    }
    return result;
}

static int decode(FILE *input, FILE *output)
{
    ISADefinition definition;
    if (isa_load_definition(definition_path(), &definition) != 0) {
        fprintf(stderr, "Could not load Example32 definition\n");
        return -1;
    }

    int result = isa_decode(&definition, input, output);
    if (result == -2) {
        fprintf(stderr, "Instruction encoding is not defined in example32.def\n");
    } else if (result == -1) {
        fprintf(stderr, "Could not decode Example32 instruction\n");
    }
    return result;
}

static ISAPlugin plugin = {
    .info = {
        .abi_version = ASMTOOL_PLUGIN_ABI_VERSION,
        .name = "example32",
        .architecture = "Example 32",
        .description = "Dependency-free 32-bit example architecture",
        .assembly_syntax = "asmtool line-oriented syntax",
        .binary_format = "raw little-endian machine words",
        .endianness = "little",
        .address_bits = 32,
        .instruction_alignment = 4
    },
    .encode = encode,
    .decode = decode
};

ISAPlugin *get_plugin(void)
{
    return &plugin;
}
```

No external library or executable is required for this example.

## 7. Build the Plugin

Add the plugin source and manifest copy to `Makefile`:

```make
EXAMPLE_PLUGIN_OUT = $(BUILD_DIR)/plugins/example32.so

$(EXAMPLE_PLUGIN_OUT): plugins/example32/example32.c
	$(MKDIR_PLUGIN)
	$(CC) $(CFLAGS) -shared -fPIC \
		$^ src/instruction_definition.c \
		-o $@
	cp plugins/example32/example32.plugin \
		$(BUILD_DIR)/plugins/example32.plugin

all: $(TARGET) $(PLUGIN_OUT) $(EXAMPLE_PLUGIN_OUT)
```

The core executable itself does not need architecture flags or architecture
libraries. `armv7m.so` and `example32.so` each contain their own metadata and
definition handling.

Platform requirement: the repository uses POSIX dynamic loading through
`dlopen`/`dlsym` and produces `.so` plugins.

## 8. Run the Plugin

Build and list plugins:

```bash
make
./build/asmtool --list-plugins build/plugins
```

Example output:

```text
armv7m - ARMv7-M Cortex-M3: Dependency-free declarative Thumb prototype
example32 - Example 32: Dependency-free 32-bit example architecture
```

Encode and decode by manifest name:

```bash
./build/asmtool --plugin example32 encode input.s output.bin
./build/asmtool --plugin example32 decode output.bin output.s
```

Or provide the shared library path explicitly:

```bash
./build/asmtool ./build/plugins/example32.so encode input.s output.bin
```

## 9. Test a New Definition

Create `input.s`:

```text
add r1, r2, r3
lw r4, r5, #12
```

Then validate both directions:

```bash
./build/asmtool --plugin example32 encode input.s output.bin
./build/asmtool --plugin example32 decode output.bin roundtrip.s
cmp input.s roundtrip.s
```

The shared engine currently performs exact textual round trips only for the
subset it can render. Normalization may be required for spacing or numeric
formats.

A focused test should cover:

1. Definition loading
2. Each instruction's encoded bytes
3. Minimum and maximum field values
4. Invalid registers
5. Invalid immediates
6. Unknown mnemonics
7. Unknown encodings
8. Little- and big-endian output
9. Encode/decode round trips
10. Byte length and end-of-file handling

## 10. Validation Checklist

Before accepting a definition, verify:

- Every fixed opcode bit is included in `match`
- Every variable operand is represented by exactly one field
- Field ranges fit inside the instruction width
- Register indices match the architecture
- Immediate sign and shift rules are implemented or rejected
- `match_mask` and `match_value` do not overlap ambiguously
- Instruction widths match `instruction_alignment` handling
- Decoding has no partial output for unsupported bytes
- Undefined or malformed definitions return an error
- The plugin export name is exactly `get_plugin`
- The ABI version matches the core

## 11. Prototype Limitations

The current shared engine is intentionally small:

- Source input is line-oriented
- Operands are comma-separated
- Fixed instruction fields use the match value
- Register tables are not yet declared in the `.def` file
- Directives and relocations are not yet supported
- Simple local labels and numeric PC-relative branches are supported
- Split/subfield encodings are not implemented
- Signed and scaled immediates need explicit field options
- Variable-length instructions need width selection in the parser
- One alignment-sized word is read at a time
- Partial custom parsing requires plugin code

These are limits of the prototype, not limits of the plugin API. A plugin may
eventually use the shared engine for its standard instructions and implement
custom handlers for pseudo-instructions, labels, relocations, or unusual operand
forms.

## 12. Extending the Shared Engine

For production-quality custom architectures, extend the definition format with:

- Named register files and aliases
- Instruction classes and pattern priorities
- Field kinds for signed, scaled, split, and shifted values
- Label and section relocations
- Variable-length instruction selection
- Pseudo-instruction expansion
- Address-based disassembly
- Endianness per field or instruction
- Multiple encoding variants
- Configuration options in the plugin manifest

Keep plugin-specific edge cases in C and keep regular instruction bit mappings
in the `.def` file. That preserves the plug-and-play goal while allowing complex
architectures to extend the engine.
