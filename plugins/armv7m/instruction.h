#ifndef INSTRUCTION_H
#define INSTRUCTION_H

#include <stdint.h>
#include "instruction_classes.h"

#define OP1_MASK 0x18000000
#define OP2_MASK 0x07800000
#define OP_MASK  0x00008000

#define OP1_SHIFT 27
#define OP2_SHIFT 20
#define OP_SHIFT 15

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

typedef struct {
    uint32_t raw_instruction;
    InstructionClass instruction_class;
} Instruction32Thumb;

InstructionClass get_instruction_class(uint32_t raw_instruction);

#endif