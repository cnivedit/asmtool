#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "instruction.h"
#include "plugin.h"
#include "utils.h"

typedef struct {
    InstructionClass instruction_class;
    const char *name;
} InstructionClassName;

static const InstructionClassName instruction_class_names[] = {
    {INSTR_CLASS_LDM_STM, "LDM_STM"},
    {INSTR_CLASS_LOAD_STORE_DUAL_EXCLUSIVE, "LOAD_STORE_DUAL_EXCLUSIVE"},
    {INSTR_CLASS_TABLE_BRANCH, "TABLE_BRANCH"},
    {INSTR_CLASS_DP_SHIFTED_REG, "DP_SHIFTED_REG"},
    {INSTR_CLASS_COPROCESSOR, "COPROCESSOR"},
    {INSTR_CLASS_DP_MODIFIED_IMM, "DP_MODIFIED_IMM"},
    {INSTR_CLASS_DP_PLAIN_BINARY_IMM, "DP_PLAIN_BINARY_IMM"},
    {INSTR_CLASS_BRANCH_MISC_CTRL, "BRANCH_MISC_CTRL"},
    {INSTR_CLASS_STORE_SINGLE, "STORE_SINGLE"},
    {INSTR_CLASS_LOAD_BYTE, "LOAD_BYTE"},
    {INSTR_CLASS_LOAD_HALFWORD, "LOAD_HALFWORD"},
    {INSTR_CLASS_LOAD_WORD, "LOAD_WORD"},
    {INSTR_CLASS_UNDEFINED, "UNDEFINED"},
    {INSTR_CLASS_DP_REGISTER, "DP_REGISTER"},
    {INSTR_CLASS_MULTIPLY, "MULTIPLY"},
    {INSTR_CLASS_LONG_MULTIPLY, "LONG_MULTIPLY"}
};

static int decode(uint32_t raw_instruction, char *output)
{
    if (output == NULL) {
        return -1;
    }

    InstructionClass instruction_class =
        get_instruction_class(raw_instruction);

    for (size_t i = 0; i < ARRAY_SIZE(instruction_class_names); i++) {
        if (instruction_class_names[i].instruction_class == instruction_class) {
            strcpy(output, instruction_class_names[i].name);
            return 0;
        }
    }

    strcpy(output, "UNDEFINED");
    return 0;
}

static int encode(const char *assembly, uint32_t *raw_instruction)
{
    if (assembly == NULL || raw_instruction == NULL) {
        return -1;
    }

    InstructionClass requested_class = INSTR_CLASS_UNDEFINED;
    bool class_found = false;

    for (size_t i = 0; i < ARRAY_SIZE(instruction_class_names); i++) {
        if (strcmp(assembly, instruction_class_names[i].name) == 0) {
            requested_class = instruction_class_names[i].instruction_class;
            class_found = true;
            break;
        }
    }

    if (!class_found || requested_class == INSTR_CLASS_UNDEFINED) {
        return -1;
    }

    for (size_t i = 0; i < ARRAY_SIZE(instruction_class_patterns); i++) {
        const InstructionClassPattern *pattern = &instruction_class_patterns[i];
        if (pattern->instruction_class != requested_class) {
            continue;
        }

        uint32_t encoded =
            ((pattern->op1.value & pattern->op1.mask) << OP1_SHIFT) |
            ((pattern->op2.value & pattern->op2.mask) << OP2_SHIFT) |
            ((pattern->op.value & pattern->op.mask) << OP_SHIFT);

        if (get_instruction_class(encoded) != requested_class) {
            return -1;
        }

        *raw_instruction = encoded;
        return 0;
    }

    return -1;
}

static ISAPlugin plugin = {
    .name = "ARMv7-M",
    .decode = decode,
    .encode = encode
};

ISAPlugin *get_plugin(void)
{
    return &plugin;
}
