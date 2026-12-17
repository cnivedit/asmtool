#ifndef INSTRUCTION_DEFINITION_H
#define INSTRUCTION_DEFINITION_H

#include <stdint.h>
#include <stdio.h>

#define ISA_MAX_INSTRUCTIONS 256
#define ISA_MAX_FIELDS 16
#define ISA_MAX_NAME 32
#define ISA_MAX_SYNTAX 128

typedef enum {
    ISA_FIELD_FIXED,
    ISA_FIELD_REGISTER,
    ISA_FIELD_IMMEDIATE,
    ISA_FIELD_PC_RELATIVE,
    ISA_FIELD_SUBFIELD,
    ISA_FIELD_SIGNED_IMMEDIATE,
    ISA_FIELD_SCALED_IMMEDIATE
} ISAFieldKind;

typedef struct {
    char name[ISA_MAX_NAME];
    unsigned high;
    unsigned low;
    ISAFieldKind kind;
    uint32_t fixed_value;
    int32_t scale;
    int32_t bias;
    unsigned sub_high[3];
    unsigned sub_low[3];
    unsigned sub_count;
} ISAField;

typedef struct {
    char name[ISA_MAX_NAME];
    char mnemonic[ISA_MAX_NAME];
    char instruction_class[ISA_MAX_NAME];
    char syntax[ISA_MAX_SYNTAX];
    unsigned width;
    uint32_t match_mask;
    uint32_t match_value;
    ISAField fields[ISA_MAX_FIELDS];
    unsigned field_count;
} ISAInstruction;

#define ISA_MAX_REGISTERS 64
typedef struct {
    char name[ISA_MAX_NAME];
    uint32_t index;
} ISARegister;

typedef struct {
    char name[ISA_MAX_NAME];
    char endianness[16];
    uint32_t address_bits;
    uint32_t instruction_alignment;
    ISARegister registers[ISA_MAX_REGISTERS];
    unsigned register_count;
    ISAInstruction instructions[ISA_MAX_INSTRUCTIONS];
    unsigned instruction_count;
} ISADefinition;

int isa_load_definition(const char *path, ISADefinition *definition);
int isa_encode(const ISADefinition *definition, FILE *input, FILE *output);
int isa_decode(const ISADefinition *definition, FILE *input, FILE *output);

#endif
