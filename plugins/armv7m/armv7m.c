#include "instruction_definition.h"
#include "plugin.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *definition_path(void)
{
    const char *path = getenv("ARMV7M_DEFINITION");
    return path != NULL && *path != '\0'
        ? path
        : "plugins/armv7m/armv7m.def";
}

static int encode(FILE *input, FILE *output)
{
    ISADefinition definition;
    if (isa_load_definition(definition_path(), &definition) != 0) {
        fprintf(stderr, "Could not load ARMv7-M instruction definition\n");
        return -1;
    }

    int result = isa_encode(&definition, input, output);
    if (result == -2) {
        fprintf(stderr, "Instruction is not defined in armv7m.def\n");
    } else if (result == -1) {
        fprintf(stderr, "Could not encode ARMv7-M instruction\n");
    }
    return result;
}

static int decode(FILE *input, FILE *output)
{
    ISADefinition definition;
    if (isa_load_definition(definition_path(), &definition) != 0) {
        fprintf(stderr, "Could not load ARMv7-M instruction definition\n");
        return -1;
    }

    int result = isa_decode(&definition, input, output);
    if (result == -2) {
        fprintf(stderr, "Instruction encoding is not defined in armv7m.def\n");
    } else if (result == -1) {
        fprintf(stderr, "Could not decode ARMv7-M instruction\n");
    }
    return result;
}

static ISAPlugin plugin = {
    .info = {
        .abi_version = ASMTOOL_PLUGIN_ABI_VERSION,
        .name = "armv7m",
        .architecture = "ARMv7-M Cortex-M3",
        .description = "Dependency-free declarative Thumb prototype",
        .assembly_syntax = "asmtool instruction definition syntax",
        .binary_format = "raw little-endian Thumb bytes",
        .endianness = "little",
        .address_bits = 32,
        .instruction_alignment = 2
    },
    .decode = decode,
    .encode = encode
};

ISAPlugin *get_plugin(void)
{
    return &plugin;
}
