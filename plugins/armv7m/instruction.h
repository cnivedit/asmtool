#ifndef INSTRUCTION_H
#define INSTRUCTION_H

#include <stdint.h>
#include "instruction_classes.h"
#include "register.h"

#define OP1_MASK 0x18000000
#define OP2_MASK 0x07F00000
#define OP_MASK  0x00008000

#define OP1_SHIFT 27
#define OP2_SHIFT 20
#define OP_SHIFT 15

#define EXTRACT_OP(INSTRUCTION, MASK, SHIFT) ((INSTRUCTION & MASK) >> SHIFT)

typedef struct{
    uint32_t mask;
    uint32_t value;
} OpPattern;

typedef struct {
    OpPattern op1;
    OpPattern op2;
    OpPattern op;

    InstructionClass instruction_class;
} InstructionClassPattern;

struct Instruction32Thumb {
    uint32_t raw_instruction;
    uint32_t op1;
    uint32_t op2;
    uint32_t op;

    Reg Rn;
    Reg Rd;
    int32_t imm;

    InstructionClass instruction_class;
};

static const InstructionClassPattern instruction_class_patterns[] = {
    /* 01 00xx0xx x */
    {
        .op1 = {0x3,  0x1},
        .op2 = {0x64, 0x00},
        .op  = {0x0,  0x0},
        .instruction_class = INSTR_CLASS_LDM_STM
    },

    /* 01 00xx1xx x */
    {
        .op1 = {0x3,  0x1},
        .op2 = {0x64, 0x04},
        .op  = {0x0,  0x0},
        .instruction_class =
            INSTR_CLASS_LOAD_STORE_DUAL_EXCLUSIVE
    },

    /* 01 01xxxxx x */
    {
        .op1 = {0x3,  0x1},
        .op2 = {0x60, 0x20},
        .op  = {0x0,  0x0},
        .instruction_class =
            INSTR_CLASS_DP_SHIFTED_REG
    },

    /* 01 1xxxxxx x */
    {
        .op1 = {0x3,  0x1},
        .op2 = {0x40, 0x40},
        .op  = {0x0,  0x0},
        .instruction_class =
            INSTR_CLASS_COPROCESSOR
    },

    /* 10 x0xxxxx 0 */
    {
        .op1 = {0x3,  0x2},
        .op2 = {0x20, 0x00},
        .op  = {0x1,  0x0},
        .instruction_class =
            INSTR_CLASS_DP_MODIFIED_IMM
    },

    /* 10 x1xxxxx 0 */
    {
        .op1 = {0x3,  0x2},
        .op2 = {0x20, 0x20},
        .op  = {0x1,  0x0},
        .instruction_class =
            INSTR_CLASS_DP_PLAIN_BINARY_IMM
    },

    /* 10 xxxxxxx 1 */
    {
        .op1 = {0x3,  0x2},
        .op2 = {0x00, 0x00},
        .op  = {0x1,  0x1},
        .instruction_class =
            INSTR_CLASS_BRANCH_MISC_CTRL
    },

    /* 11 000xxx0 x */
    {
        .op1 = {0x3,  0x3},
        .op2 = {0x78, 0x00},
        .op  = {0x0,  0x0},
        .instruction_class =
            INSTR_CLASS_STORE_SINGLE
    },

    /* 11 00xx001 x */
    {
        .op1 = {0x3,  0x3},
        .op2 = {0x67, 0x01},
        .op  = {0x0,  0x0},
        .instruction_class =
            INSTR_CLASS_LOAD_BYTE
    },

    /* 11 00xx011 x */
    {
        .op1 = {0x3,  0x3},
        .op2 = {0x67, 0x03},
        .op  = {0x0,  0x0},
        .instruction_class =
            INSTR_CLASS_LOAD_HALFWORD
    },

    /* 11 00xx101 x */
    {
        .op1 = {0x3,  0x3},
        .op2 = {0x67, 0x05},
        .op  = {0x0,  0x0},
        .instruction_class =
            INSTR_CLASS_LOAD_WORD
    },

    /* 11 00xx111 x */
    {
        .op1 = {0x3,  0x3},
        .op2 = {0x67, 0x07},
        .op  = {0x0,  0x0},
        .instruction_class =
            INSTR_CLASS_UNDEFINED
    },

    /* 11 010xxxx x */
    {
        .op1 = {0x3,  0x3},
        .op2 = {0x70, 0x20},
        .op  = {0x0,  0x0},
        .instruction_class =
            INSTR_CLASS_DP_REGISTER
    },

    /* 11 0110xxx x */
    {
        .op1 = {0x3,  0x3},
        .op2 = {0x78, 0x30},
        .op  = {0x0,  0x0},
        .instruction_class =
            INSTR_CLASS_MULTIPLY
    },

    /* 11 0111xxx x */
    {
        .op1 = {0x3,  0x3},
        .op2 = {0x78, 0x38},
        .op  = {0x0,  0x0},
        .instruction_class =
            INSTR_CLASS_LONG_MULTIPLY
    },

    /* 11 1xxxxxx x */
    {
        .op1 = {0x3,  0x3},
        .op2 = {0x40, 0x40},
        .op  = {0x0,  0x0},
        .instruction_class =
            INSTR_CLASS_COPROCESSOR
    }
};

#endif