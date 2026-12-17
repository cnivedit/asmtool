#include <stdio.h>
#include <string.h>

#include "plugin.h"
#include "plugin_loader.h"

int main(int argc, char *argv[])
{
    if (argc == 2 && strcmp(argv[1], "--list-plugins") == 0) {
        return list_plugins("build/plugins") == 0 ? 0 : 1;
    }
    if (argc == 3 && strcmp(argv[1], "--list-plugins") == 0) {
        return list_plugins(argv[2]) == 0 ? 0 : 1;
    }

    if (argc == 6 && strcmp(argv[1], "--plugin") == 0) {
        char *mode = argv[3];
        if (strcmp(mode, "encode") != 0 && strcmp(mode, "decode") != 0) {
            fprintf(stderr, "Usage: %s --plugin <name|path> "
                            "<encode|decode> <input-file> <output-file>\n",
                    argv[0]);
            return 1;
        }
        argv[1] = argv[2];
        argv[2] = mode;
        argv[3] = argv[4];
        argv[4] = argv[5];
        argc = 5;
    }

    if (argc != 5 ||
        (strcmp(argv[2], "encode") != 0 &&
         strcmp(argv[2], "decode") != 0)) {
        fprintf(stderr,
                "Usage: %s <plugin.so> <encode|decode> <input-file> <output-file>\n",
                argv[0]);
        return 1;
    }

    int encode_mode = strcmp(argv[2], "encode") == 0;
    if (strcmp(argv[3], argv[4]) == 0) {
        fprintf(stderr, "Input and output paths must be different\n");
        return 1;
    }

    ISAPlugin *plugin = resolve_plugin(argv[1], "build/plugins");
    if (plugin == NULL) {
        return 1;
    }
    if ((encode_mode && plugin->encode == NULL) ||
        (!encode_mode && plugin->decode == NULL)) {
        fprintf(stderr, "Plugin does not support %s\n", argv[2]);
        unload_plugin();
        return 1;
    }

    FILE *input = fopen(argv[3], encode_mode ? "r" : "rb");
    if (input == NULL) {
        perror("Could not open input file");
        unload_plugin();
        return 1;
    }

    FILE *output = fopen(argv[4], encode_mode ? "wb" : "w");
    if (output == NULL) {
        perror("Could not open output file");
        fclose(input);
        unload_plugin();
        return 1;
    }

    int result = encode_mode
        ? plugin->encode(input, output)
        : plugin->decode(input, output);
    if (fclose(input) != 0 && result == 0) {
        perror("Error closing input file");
        result = 1;
    }
    if (fclose(output) != 0 && result == 0) {
        perror("Error closing output file");
        result = 1;
    }

    unload_plugin();
    return result == 0 ? 0 : 1;
}
