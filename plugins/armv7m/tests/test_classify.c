#include <stdio.h>
#include <stdint.h>
#include <string.h>

#include "instruction.h"
#include "instruction_classes.h"
#include "plugin.h"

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

static void assert_plugin_class(ISAPlugin *plugin,
                                const char *name,
                                uint32_t raw_instruction,
                                const char *expected)
{
    char output[128] = {0};

    if (plugin->decode(raw_instruction, output) != 0 ||
        strcmp(output, expected) != 0) {
        printf("[FAIL] %s: got=%s expected=%s\n",
               name, output, expected);
        failures++;
    } else {
        printf("[PASS] %s\n", name);
    }
}

int main(void)
{
    uint32_t inst1 = 0x08000000; // should match LDM/STM pattern
    uint32_t inst2 = 0x0A000000; // DP shifted reg (example)
    uint32_t inst3 = 0x1C000000; // coprocessor-ish pattern

    assert_eq("inst1",
        get_instruction_class(inst1),
        INSTR_CLASS_LDM_STM);

    assert_eq("inst2",
        get_instruction_class(inst2),
        INSTR_CLASS_DP_SHIFTED_REG);

    assert_eq("inst3",
        get_instruction_class(inst3),
        INSTR_CLASS_COPROCESSOR);
    assert_eq("load word pattern",
        get_instruction_class(0x18500000),
        INSTR_CLASS_LOAD_WORD);

    ISAPlugin *plugin = get_plugin();
    assert_plugin_class(plugin, "decode class", inst1, "LDM_STM");

    uint32_t encoded = 0;
    if (plugin->encode("DP_SHIFTED_REG", &encoded) != 0) {
        printf("[FAIL] encode class\n");
        failures++;
    } else {
        assert_eq("encode class",
                  get_instruction_class(encoded),
                  INSTR_CLASS_DP_SHIFTED_REG);
    }

    if (plugin->encode("LOAD_WORD", &encoded) != 0) {
        printf("[FAIL] encode load class\n");
        failures++;
    } else {
        assert_eq("encode load class",
                  get_instruction_class(encoded),
                  INSTR_CLASS_LOAD_WORD);
    }

    encoded = 0xDEADBEEF;
    if (plugin->encode("NOT_A_CLASS", &encoded) == 0 ||
        encoded != 0xDEADBEEF) {
        printf("[FAIL] reject unknown class\n");
        failures++;
    } else {
        printf("[PASS] reject unknown class\n");
    }

    return failures == 0 ? 0 : 1;
}