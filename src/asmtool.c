#include <stdio.h>

#include "plugin.h"
#include "plugin_loader.h"

int main(int argc, char *argv[])
{
    if (argc != 2) {
        fprintf(stderr,
                "Usage: %s plugin.so\n",
                argv[0]);

        return 1;
    }

    ISAPlugin *plugin =
        load_plugin(argv[1]);

    if (plugin == NULL) {
        return 1;
    }

    printf("Loaded plugin: %s\n",
           plugin->name);

    char buffer[128];

    plugin->decode(
        0x12345678,
        buffer);

    printf("Decode result: %s\n",
           buffer);

    unload_plugin();

    return 0;
}