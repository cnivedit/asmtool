#ifndef PLUGIN_H
#define PLUGIN_H

#include <stdio.h>
#include <stdint.h>

#define ASMTOOL_PLUGIN_ABI_VERSION 1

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

#endif
