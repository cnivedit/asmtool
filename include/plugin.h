#ifndef PLUGIN_H
#define PLUGIN_H

#include <stdint.h>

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

#endif