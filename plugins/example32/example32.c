#include "instruction_definition.h"
#include "plugin.h"

#include <stdio.h>
#include <stdlib.h>

static const char *definition_path(void)
{
    const char *path = getenv("EXAMPLE32_DEFINITION");
    return path != NULL && *path != '\0' ? path : "plugins/example32/example32.def";
}

static int transfer(FILE *input, FILE *output, int encode)
{
    ISADefinition definition;
    if (isa_load_definition(definition_path(), &definition) != 0) {
        fprintf(stderr, "Could not load Example32 instruction definition\n");
        return -1;
    }
    FILE *buffer = tmpfile();
    if (buffer == NULL) return -1;
    unsigned char bytes[4096];
    for (;;) {
        size_t count = fread(bytes, 1, sizeof(bytes), input);
        if (count != 0 && fwrite(bytes, 1, count, buffer) != count) {
            fclose(buffer);
            return -1;
        }
        if (count != sizeof(bytes)) {
            if (ferror(input)) {
                fclose(buffer);
                return -1;
            }
            break;
        }
    }
    rewind(buffer);
    int result = encode ? isa_encode(&definition, buffer, output)
                        : isa_decode(&definition, buffer, output);
    fclose(buffer);
    return result;
}

static ISAPlugin plugin = {
    .info = {
        .abi_version = ASMTOOL_PLUGIN_ABI_VERSION,
        .name = "example32",
        .architecture = "Example 32",
        .description = "Small fixed-width declarative reference architecture",
        .assembly_syntax = "asmtool instruction definition syntax",
        .binary_format = "raw little-endian 32-bit words",
        .endianness = "little",
        .address_bits = 32,
        .instruction_alignment = 4
    },
    .decode = NULL,
    .encode = NULL
};

static int encode(FILE *input, FILE *output) { return transfer(input, output, 1); }
static int decode(FILE *input, FILE *output) { return transfer(input, output, 0); }

ISAPlugin *get_plugin(void)
{
    plugin.encode = encode;
    plugin.decode = decode;
    return &plugin;
}
