#include "instruction.h"
#include "utils.h"
#include <stdbool.h>
#include <stddef.h>

void init_opcode(Instruction32Thumb* instruction)
{
    instruction->op1 = EXTRACT_OP(instruction->raw_instruction, OP1_MASK, OP1_SHIFT);
    instruction->op2 = EXTRACT_OP(instruction->raw_instruction, OP2_MASK, OP2_SHIFT);
    instruction->op = EXTRACT_OP(instruction->raw_instruction, OP_MASK, OP_SHIFT);
}

static bool match_pattern(uint32_t field, OpPattern pattern)
{
    return (field & pattern.mask)
            == pattern.value;
}

static bool match_instruction_class(uint32_t op1, uint32_t op2, uint32_t op, const InstructionClassPattern *pattern)
{
    return
        match_pattern(op1, pattern->op1) &&
        match_pattern(op2, pattern->op2) &&
        match_pattern(op, pattern->op);
}

void init_instruction_class(Instruction32Thumb* instruction)
{
    init_opcode(instruction);
    instruction->instruction_class = INSTR_CLASS_UNDEFINED;

    for (size_t i = 0; i < ARRAY_SIZE(instruction_class_patterns); i++)
    {
        if (match_instruction_class(instruction->op1, instruction->op2, instruction->op, &instruction_class_patterns[i]))
        {
            instruction->instruction_class = instruction_class_patterns[i].instruction_class;
        }
    }
}

InstructionClass get_instruction_class(uint32_t raw_instruction)
{
    Instruction32Thumb instruction = {
        .raw_instruction = raw_instruction
    };

    init_instruction_class(&instruction);
    return instruction.instruction_class;
}