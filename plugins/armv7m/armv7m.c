#include "plugin.h"
#include <stdio.h>

static int decode(uint32_t instruction,
                  char *output)
{
    sprintf(output,
            "decoded 0x%08X",
            instruction);

    return 0;
}

static int encode(const char *assembly,
                  uint32_t *instruction)
{
    *instruction = 0x12345678;

    return 0;
}

static ISAPlugin plugin = {
    .name = "dummy",
    .decode = decode,
    .encode = encode
};

ISAPlugin *get_plugin(void)
{
    return &plugin;
}