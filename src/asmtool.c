#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "plugin.h"
#include "plugin_loader.h"

#define ASMTOOL_VERSION "0.1.0"

static void print_help(const char *program)
{
    printf("Usage:\n");
    printf("  %s <plugin.so|plugin-name> <encode|decode> <input> <output>\n", program);
    printf("  %s --plugin <name|path> <encode|decode> <input> <output>\n", program);
    printf("  %s --list-plugins [directory]\n", program);
    printf("  %s --help\n", program);
    printf("  %s --version\n", program);
    printf("\nInput and output may be '-' to use stdin or stdout.\n");
    printf("ASMTOOL_PLUGIN_DIR overrides the default plugin directory.\n");
}

static const char *plugin_directory(void)
{
    const char *directory = getenv("ASMTOOL_PLUGIN_DIR");
    return directory != NULL && *directory != '\0' ? directory : "build/plugins";
}

int main(int argc, char *argv[])
{
    if (argc == 2 && strcmp(argv[1], "--help") == 0) {
        print_help(argv[0]);
        return 0;
    }
    if (argc == 2 && strcmp(argv[1], "--version") == 0) {
        printf("asmtool %s\n", ASMTOOL_VERSION);
        return 0;
    }
    if (argc == 2 && strcmp(argv[1], "--list-plugins") == 0) {
        return list_plugins(plugin_directory()) == 0 ? 0 : 1;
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
    if (strcmp(argv[3], argv[4]) == 0 && strcmp(argv[3], "-") != 0) {
        fprintf(stderr, "Input and output paths must be different\n");
        return 1;
    }

    ISAPlugin *plugin = resolve_plugin(argv[1], plugin_directory());
    if (plugin == NULL) {
        return 1;
    }
    if ((encode_mode && plugin->encode == NULL) ||
        (!encode_mode && plugin->decode == NULL)) {
        fprintf(stderr, "Plugin does not support %s\n", argv[2]);
        unload_plugin();
        return 1;
    }

    FILE *input = strcmp(argv[3], "-") == 0
        ? (encode_mode ? stdin : stdin)
        : fopen(argv[3], encode_mode ? "r" : "rb");
    if (input == NULL) {
        perror("Could not open input file");
        unload_plugin();
        return 1;
    }

    FILE *output = strcmp(argv[4], "-") == 0
        ? (encode_mode ? stdout : stdout)
        : fopen(argv[4], encode_mode ? "wb" : "w");
    if (output == NULL) {
        perror("Could not open output file");
        if (input != stdin) {
            fclose(input);
        }
        unload_plugin();
        return 1;
    }

    int result = encode_mode
        ? plugin->encode(input, output)
        : plugin->decode(input, output);
    if (input != stdin && fclose(input) != 0 && result == 0) {
        perror("Error closing input file");
        result = 1;
    }
    if (output != stdout && fclose(output) != 0 && result == 0) {
        perror("Error closing output file");
        result = 1;
    }

    unload_plugin();
    return result == 0 ? 0 : 1;
}
