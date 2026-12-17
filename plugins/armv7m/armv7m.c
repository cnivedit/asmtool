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

    FILE *source = tmpfile();
    FILE *binary = tmpfile();
    if (source == NULL || binary == NULL) {
        if (source != NULL) fclose(source);
        if (binary != NULL) fclose(binary);
        fprintf(stderr, "Could not create temporary ARM buffers\n");
        return -1;
    }

    unsigned char buffer[4096];
    for (;;) {
        size_t count = fread(buffer, 1, sizeof(buffer), input);
        if (count != 0 && fwrite(buffer, 1, count, source) != count) {
            fclose(source);
            fclose(binary);
            return -1;
        }
        if (count != sizeof(buffer)) {
            if (ferror(input)) {
                fclose(source);
                fclose(binary);
                return -1;
            }
            break;
        }
    }
    rewind(source);

    int result = isa_encode(&definition, source, binary);
    if (result == -2) {
        fprintf(stderr, "Instruction is not defined in armv7m.def\n");
    } else if (result == -1) {
        fprintf(stderr, "Could not encode ARMv7-M instruction\n");
    }
    if (result == 0) {
        rewind(binary);
        for (;;) {
            size_t count = fread(buffer, 1, sizeof(buffer), binary);
            if (count != 0 && fwrite(buffer, 1, count, output) != count) {
                result = -1;
            }
            if (count != sizeof(buffer)) {
                if (ferror(binary) && result == 0) result = -1;
                break;
            }
        }
    }
    fclose(source);
    fclose(binary);
    return result;
}

static int decode(FILE *input, FILE *output)
{
    ISADefinition definition;
    if (isa_load_definition(definition_path(), &definition) != 0) {
        fprintf(stderr, "Could not load ARMv7-M instruction definition\n");
        return -1;
    }

    FILE *source = tmpfile();
    FILE *assembly = tmpfile();
    if (source == NULL || assembly == NULL) {
        if (source != NULL) fclose(source);
        if (assembly != NULL) fclose(assembly);
        fprintf(stderr, "Could not create temporary ARM buffers\n");
        return -1;
    }
    unsigned char buffer[4096];
    for (;;) {
        size_t count = fread(buffer, 1, sizeof(buffer), input);
        if (count != 0 && fwrite(buffer, 1, count, source) != count) {
            fclose(source);
            fclose(assembly);
            return -1;
        }
        if (count != sizeof(buffer)) {
            if (ferror(input)) {
                fclose(source);
                fclose(assembly);
                return -1;
            }
            break;
        }
    }
    rewind(source);

    int result = isa_decode(&definition, source, assembly);
    if (result == -2) {
        fprintf(stderr, "Instruction encoding is not defined in armv7m.def\n");
    } else if (result == -1) {
        fprintf(stderr, "Could not decode ARMv7-M instruction\n");
    }
    if (result == 0) {
        rewind(assembly);
        for (;;) {
            size_t count = fread(buffer, 1, sizeof(buffer), assembly);
            if (count != 0 && fwrite(buffer, 1, count, output) != count) {
                result = -1;
            }
            if (count != sizeof(buffer)) {
                if (ferror(assembly) && result == 0) result = -1;
                break;
            }
        }
    }
    fclose(source);
    fclose(assembly);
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
