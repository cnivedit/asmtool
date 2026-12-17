#ifndef INSTRUCTION_CLASSES_H
#define INSTRUCTION_CLASSES_H

#include <stdint.h>

typedef struct Instruction32Thumb Instruction32Thumb;

typedef enum {
    INSTR_CLASS_LDM_STM,
    INSTR_CLASS_LOAD_STORE_DUAL_EXCLUSIVE,
    INSTR_CLASS_TABLE_BRANCH,
    INSTR_CLASS_DP_SHIFTED_REG,
    INSTR_CLASS_COPROCESSOR,
    INSTR_CLASS_DP_MODIFIED_IMM,
    INSTR_CLASS_DP_PLAIN_BINARY_IMM,
    INSTR_CLASS_BRANCH_MISC_CTRL,
    INSTR_CLASS_STORE_SINGLE,
    INSTR_CLASS_LOAD_BYTE,
    INSTR_CLASS_LOAD_HALFWORD,
    INSTR_CLASS_LOAD_WORD,
    INSTR_CLASS_UNDEFINED,
    INSTR_CLASS_DP_REGISTER,
    INSTR_CLASS_MULTIPLY,
    INSTR_CLASS_LONG_MULTIPLY
} InstructionClass;

void init_opcode(Instruction32Thumb* instruction);
void init_instruction_class(Instruction32Thumb* instruction);
InstructionClass get_instruction_class(uint32_t raw_instruction);

#endif