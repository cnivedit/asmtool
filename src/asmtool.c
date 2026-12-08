#include <ctype.h>
#include <errno.h>
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "plugin.h"
#include "plugin_loader.h"

#define INPUT_LINE_SIZE 256
#define DECODE_OUTPUT_SIZE 128

static char *trim_line(char *line)
{
    while (isspace((unsigned char)*line)) {
        line++;
    }

    char *end = line + strlen(line);
    while (end > line && isspace((unsigned char)end[-1])) {
        *--end = '\0';
    }

    return line;
}

static int parse_hex_word(const char *text, uint32_t *instruction)
{
    if (*text == '-') {
        return -1;
    }

    errno = 0;
    char *end;
    unsigned long value = strtoul(text, &end, 16);

    if (text == end || *end != '\0' || errno == ERANGE ||
        value > UINT32_MAX) {
        return -1;
    }

    *instruction = (uint32_t)value;
    return 0;
}

static int process_file(ISAPlugin *plugin,
                        int encode_mode,
                        FILE *input,
                        FILE *output)
{
    char line[INPUT_LINE_SIZE];
    size_t line_number = 0;

    while (fgets(line, sizeof(line), input) != NULL) {
        line_number++;

        if (strchr(line, '\n') == NULL) {
            int next = fgetc(input);
            if (next != EOF) {
                fprintf(stderr, "Input line %zu is too long\n", line_number);
                return 1;
            }
            if (ferror(input)) {
                perror("Error reading input");
                return 1;
            }
        }

        char *value = trim_line(line);
        if (*value == '\0') {
            continue;
        }

        uint32_t instruction;
        if (encode_mode) {
            if (plugin->encode(value, &instruction) != 0) {
                fprintf(stderr,
                        "Could not encode input line %zu: %s\n",
                        line_number,
                        value);
                return 1;
            }

            if (fprintf(output, "0x%08" PRIX32 "\n", instruction) < 0) {
                perror("Error writing output");
                return 1;
            }
        } else {
            char decoded[DECODE_OUTPUT_SIZE];
            if (parse_hex_word(value, &instruction) != 0) {
                fprintf(stderr,
                        "Invalid hexadecimal instruction on line %zu: %s\n",
                        line_number,
                        value);
                return 1;
            }

            if (plugin->decode(instruction, decoded) != 0) {
                fprintf(stderr,
                        "Could not decode instruction on line %zu\n",
                        line_number);
                return 1;
            }

            if (fprintf(output, "%s\n", decoded) < 0) {
                perror("Error writing output");
                return 1;
            }
        }
    }

    if (ferror(input)) {
        perror("Error reading input");
        return 1;
    }

    return 0;
}

int main(int argc, char *argv[])
{
    if (argc != 5 ||
        (strcmp(argv[2], "encode") != 0 &&
         strcmp(argv[2], "decode") != 0)) {
        fprintf(stderr,
                "Usage: %s <plugin.so> <encode|decode> "
                "<input.txt> <output.txt>\n",
                argv[0]);
        return 1;
    }

    int encode_mode = strcmp(argv[2], "encode") == 0;
    if (strcmp(argv[3], argv[4]) == 0) {
        fprintf(stderr, "Input and output paths must be different\n");
        return 1;
    }

    ISAPlugin *plugin = load_plugin(argv[1]);
    if (plugin == NULL) {
        return 1;
    }
    if ((encode_mode && plugin->encode == NULL) ||
        (!encode_mode && plugin->decode == NULL)) {
        fprintf(stderr, "Plugin does not support %s\n", argv[2]);
        unload_plugin();
        return 1;
    }

    FILE *input = fopen(argv[3], "r");
    if (input == NULL) {
        perror("Could not open input file");
        unload_plugin();
        return 1;
    }

    FILE *output = fopen(argv[4], "w");
    if (output == NULL) {
        perror("Could not open output file");
        fclose(input);
        unload_plugin();
        return 1;
    }

    int result = process_file(plugin, encode_mode, input, output);
    if (fclose(input) != 0 && result == 0) {
        perror("Error closing input file");
        result = 1;
    }
    if (fclose(output) != 0 && result == 0) {
        perror("Error closing output file");
        result = 1;
    }

    unload_plugin();
    return result;
}
