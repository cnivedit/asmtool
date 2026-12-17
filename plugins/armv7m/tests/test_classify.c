#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "instruction.h"
#include "instruction_classes.h"
#include "plugin.h"
#include "instruction_definition.h"

ISAPlugin *get_plugin(void);

static int failures;

static void assert_eq(const char *name,
                      InstructionClass got,
                      InstructionClass expected)
{
    if (got != expected) {
        printf("[FAIL] %s: got=%d expected=%d\n",
               name, got, expected);
        failures++;
    } else {
        printf("[PASS] %s\n", name);
    }
}

static void test_file_plugin(ISAPlugin *plugin)
{
    FILE *assembly = tmpfile();
    FILE *binary = tmpfile();
    FILE *disassembly = tmpfile();
    FILE *reassembled = tmpfile();
    if (assembly == NULL || binary == NULL || disassembly == NULL ||
        reassembled == NULL) {
        perror("Could not create test files");
        failures++;
        goto cleanup;
    }

    fputs("movs r0, #1\nadds r0, #2\nsubs r0, #1\n"
          "cmp r0, #2\nbx lr\nnop\nands r0, r1\n"
          "adds r0, r1, r2\nbne #2\n", assembly);
    rewind(assembly);

    if (plugin->encode(assembly, binary) != 0 ||
        fflush(binary) != 0 ||
        fseek(binary, 0, SEEK_END) != 0) {
        printf("[FAIL] assemble Thumb instructions\n");
        failures++;
        goto cleanup;
    }

    long binary_size = ftell(binary);
    if (binary_size != 18 || fseek(binary, 0, SEEK_SET) != 0) {
        printf("[FAIL] assembled instruction size: got=%ld expected=18\n",
               binary_size);
        failures++;
        goto cleanup;
    }

    uint8_t bytes[18];
    if (fread(bytes, 1, sizeof(bytes), binary) != sizeof(bytes) ||
        bytes[0] != 0x01 || bytes[1] != 0x20 ||
        bytes[2] != 0x02 || bytes[3] != 0x30) {
        printf("[FAIL] assembled instruction bytes\n");
        failures++;
        goto cleanup;
    }

    rewind(binary);
    if (plugin->decode(binary, disassembly) != 0 ||
        fflush(disassembly) != 0 ||
        fseek(disassembly, 0, SEEK_SET) != 0) {
        printf("[FAIL] disassemble Thumb instructions\n");
        failures++;
        goto cleanup;
    }

    char text[256] = {0};
    size_t text_size = fread(text, 1, sizeof(text) - 1, disassembly);
    text[text_size] = '\0';
    if (strstr(text, "movs") == NULL || strstr(text, "adds") == NULL) {
        printf("[FAIL] decoded assembly output: %s\n", text);
        failures++;
    } else {
        rewind(disassembly);
        if (plugin->encode(disassembly, reassembled) != 0 ||
            fflush(reassembled) != 0 ||
            fseek(reassembled, 0, SEEK_END) != 0 ||
            ftell(reassembled) != binary_size ||
            fseek(reassembled, 0, SEEK_SET) != 0 ||
            fseek(binary, 0, SEEK_SET) != 0) {
            printf("[FAIL] reassemble disassembled output\n");
            failures++;
            goto cleanup;
        }

        uint8_t roundtrip_bytes[18];
        if (fread(roundtrip_bytes, 1, sizeof(roundtrip_bytes), reassembled) !=
                sizeof(roundtrip_bytes) ||
            memcmp(bytes, roundtrip_bytes, sizeof(bytes)) != 0) {
            printf("[FAIL] byte-for-byte assembly round trip\n");
            failures++;
        } else {
            printf("[PASS] byte-for-byte assembly round trip\n");
        }
    }

cleanup:
    if (assembly != NULL) {
        fclose(assembly);
    }
    if (binary != NULL) {
        fclose(binary);
    }
    if (disassembly != NULL) {
        fclose(disassembly);
    }
    if (reassembled != NULL) {
        fclose(reassembled);
    }
}

static void test_declarative_definition(void)
{
    ISADefinition definition;
    if (isa_load_definition("plugins/armv7m/armv7m.def", &definition) != 0) {
        printf("[FAIL] load ARMv7-M instruction definition\n");
        failures++;
        return;
    }
    if (definition.register_count != 16 ||
        strcmp(definition.registers[14].name, "lr") != 0 ||
        definition.registers[14].index != 14) {
        printf("[FAIL] declarative ARMv7-M register file\n");
        failures++;
        return;
    }

    FILE *assembly = tmpfile();
    FILE *binary = tmpfile();
    FILE *disassembly = tmpfile();
    if (assembly == NULL || binary == NULL || disassembly == NULL) {
        printf("[FAIL] create declarative definition test files\n");
        failures++;
        if (assembly != NULL) fclose(assembly);
        if (binary != NULL) fclose(binary);
        if (disassembly != NULL) fclose(disassembly);
        return;
    }

    fputs("movs r0, #1\nadds r0, #2\n", assembly);
    rewind(assembly);
    if (isa_encode(&definition, assembly, binary) != 0) {
        printf("[FAIL] encode declarative ARMv7-M instructions\n");
        failures++;
        goto cleanup;
    }
    fflush(binary);
    rewind(binary);
    unsigned char bytes[4];
    if (fread(bytes, 1, sizeof(bytes), binary) != sizeof(bytes) ||
        bytes[0] != 0x01 || bytes[1] != 0x20 ||
        bytes[2] != 0x02 || bytes[3] != 0x30) {
        printf("[FAIL] declarative ARMv7-M instruction bytes\n");
        failures++;
        goto cleanup;
    }

    rewind(binary);
    if (isa_decode(&definition, binary, disassembly) != 0) {
        printf("[FAIL] decode declarative ARMv7-M instructions\n");
        failures++;
        goto cleanup;
    }
    fflush(disassembly);
    rewind(disassembly);
    char text[128] = {0};
    fread(text, 1, sizeof(text) - 1, disassembly);
    if (strstr(text, "movs r0, #0x1") == NULL ||
        strstr(text, "adds r0, #0x2") == NULL) {
        printf("[FAIL] declarative ARMv7-M disassembly: %s\n", text);
        failures++;
    } else {
        printf("[PASS] declarative ARMv7-M instruction definition\n");
    }

cleanup:
    fclose(assembly);
    fclose(binary);
    fclose(disassembly);
}

int main(void)
{
    assert_eq("inst1",
        get_instruction_class(0x08000000),
        INSTR_CLASS_LDM_STM);

    assert_eq("inst2",
        get_instruction_class(0x0A000000),
        INSTR_CLASS_DP_SHIFTED_REG);

    assert_eq("inst3",
        get_instruction_class(0x1C000000),
        INSTR_CLASS_COPROCESSOR);

    assert_eq("load word pattern",
        get_instruction_class(0x18500000),
        INSTR_CLASS_LOAD_WORD);

    ISAPlugin *plugin = get_plugin();
    test_file_plugin(plugin);
    test_declarative_definition();

    return failures == 0 ? 0 : 1;
}
