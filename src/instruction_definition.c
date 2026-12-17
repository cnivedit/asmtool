#include "instruction_definition.h"

#include <ctype.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>

static void trim(char *text)
{
    char *start = text;
    while (isspace((unsigned char)*start)) {
        start++;
    }
    if (start != text) {
        memmove(text, start, strlen(start) + 1);
    }

    size_t length = strlen(text);
    while (length > 0 && isspace((unsigned char)text[length - 1])) {
        text[--length] = '\0';
    }
}

static ISAFieldKind parse_field_kind(const char *text)
{
    if (strcmp(text, "register") == 0) {
        return ISA_FIELD_REGISTER;
    }
    if (strcmp(text, "immediate") == 0) {
        return ISA_FIELD_IMMEDIATE;
    }
    if (strcmp(text, "pc_relative") == 0) {
        return ISA_FIELD_PC_RELATIVE;
    }
    if (strcmp(text, "subfield") == 0) {
        return ISA_FIELD_SUBFIELD;
    }
    if (strcmp(text, "signed_immediate") == 0) {
        return ISA_FIELD_SIGNED_IMMEDIATE;
    }
    if (strncmp(text, "scaled_immediate", 16) == 0) {
        return ISA_FIELD_SCALED_IMMEDIATE;
    }
    return ISA_FIELD_FIXED;
}

static long parse_number(const char *text)
{
    return strtol(text, NULL, 0);
}

static int parse_range(const char *text, unsigned *high, unsigned *low)
{
    char copy[32];
    snprintf(copy, sizeof(copy), "%s", text);
    char *colon = strchr(copy, ':');
    if (colon == NULL) {
        return -1;
    }
    *colon = '\0';
    *high = (unsigned)parse_number(copy);
    *low = (unsigned)parse_number(colon + 1);
    return *high >= *low ? 0 : -1;
}

static uint32_t field_mask(unsigned high, unsigned low)
{
    if (high >= 32) {
        return 0;
    }
    uint64_t width = (uint64_t)high - low + 1;
    uint64_t mask = width == 32 ? UINT32_MAX : ((UINT64_C(1) << width) - 1);
    return (uint32_t)(mask << low);
}

static int field_value_fits(const ISAField *field, int64_t value)
{
    unsigned width = field->high - field->low + 1;
    if (width >= 32) {
        return field->kind == ISA_FIELD_SIGNED_IMMEDIATE
            ? value >= INT32_MIN && value <= INT32_MAX
            : value >= 0;
    }
    if (field->kind == ISA_FIELD_SIGNED_IMMEDIATE ||
        field->kind == ISA_FIELD_PC_RELATIVE) {
        int64_t minimum = -(INT64_C(1) << (width - 1));
        int64_t maximum = (INT64_C(1) << (width - 1)) - 1;
        return value >= minimum && value <= maximum;
    }
    return value >= 0 && (uint64_t)value < (UINT64_C(1) << width);
}

static int parse_field(ISAField *field, const char *value)
{
    char copy[128];
    snprintf(copy, sizeof(copy), "%s", value);

    char *comma = strchr(copy, ',');
    if (comma == NULL) {
        return -1;
    }
    *comma = '\0';
    char *range = comma + 1;
    char *kind_text = strchr(range, ',');
    if (kind_text == NULL) {
        return -1;
    }
    *kind_text = '\0';
    kind_text++;
    trim(copy);
    trim(range);
    trim(kind_text);

    size_t name_length = strlen(copy);
    if (name_length >= sizeof(field->name)) {
        name_length = sizeof(field->name) - 1;
    }
    memcpy(field->name, copy, name_length);
    field->name[name_length] = '\0';
    field->kind = parse_field_kind(kind_text);
    field->fixed_value = 0;
    field->scale = 1;
    field->bias = 0;
    char *scale_separator = strpbrk(kind_text, ":=");
    if (field->kind == ISA_FIELD_SCALED_IMMEDIATE &&
        scale_separator != NULL) {
        field->scale = (int32_t)parse_number(scale_separator + 1);
    }
    field->sub_count = 0;
    if (field->kind == ISA_FIELD_SUBFIELD) {
        char *part = range;
        while (part != NULL && field->sub_count < 3) {
            char *separator = strchr(part, '|');
            if (separator != NULL) {
                *separator = '\0';
            }
            if (parse_range(part,
                            &field->sub_high[field->sub_count],
                            &field->sub_low[field->sub_count]) != 0) {
                return -1;
            }
            field->sub_count++;
            part = separator == NULL ? NULL : separator + 1;
        }
        if (field->sub_count == 0) {
            return -1;
        }
    } else if (parse_range(range, &field->high, &field->low) != 0) {
        return -1;
    }
    return 0;
}

int isa_load_definition(const char *path, ISADefinition *definition)
{
    memset(definition, 0, sizeof(*definition));
    FILE *file = fopen(path, "r");
    if (file == NULL) {
        return -1;
    }

    char line[512];
    ISAInstruction *instruction = NULL;
    ISARegister *register_entry = NULL;
    while (fgets(line, sizeof(line), file) != NULL) {
        trim(line);
        if (line[0] == '\0' || line[0] == '#') {
            continue;
        }

        if (line[0] == '[') {
            char *close = strchr(line, ']');
            if (close == NULL) {
                fclose(file);
                return -1;
            }
            *close = '\0';
            char *section = line + 1;
            if (strncmp(section, "instruction ", 12) == 0) {
                register_entry = NULL;
                if (definition->instruction_count >= ISA_MAX_INSTRUCTIONS) {
                    fclose(file);
                    return -1;
                }
                instruction = &definition->instructions[
                    definition->instruction_count++];
                snprintf(instruction->name, sizeof(instruction->name), "%s",
                         section + 12);
                snprintf(instruction->mnemonic, sizeof(instruction->mnemonic),
                         "%s", section + 12);
            } else if (strncmp(section, "isa ", 4) == 0) {
                instruction = NULL;
                register_entry = NULL;
                snprintf(definition->name, sizeof(definition->name), "%s",
                         section + 4);
            } else if (strncmp(section, "register ", 9) == 0) {
                if (definition->register_count < ISA_MAX_REGISTERS) {
                    register_entry =
                        &definition->registers[definition->register_count++];
                    snprintf(register_entry->name,
                             sizeof(register_entry->name),
                             "%s", section + 9);
                }
                instruction = NULL;
            } else {
                instruction = NULL;
                register_entry = NULL;
            }
            continue;
        }

        char *equals = strchr(line, '=');
        if (equals == NULL) {
            continue;
        }
        *equals = '\0';
        char *key = line;
        char *value = equals + 1;
        trim(key);
        trim(value);

        if (register_entry != NULL) {
            if (strcmp(key, "index") == 0) {
                register_entry->index = (uint32_t)parse_number(value);
            }
        } else if (instruction == NULL) {
            if (strcmp(key, "endianness") == 0) {
                snprintf(definition->endianness,
                         sizeof(definition->endianness), "%s", value);
            } else if (strcmp(key, "address_bits") == 0) {
                definition->address_bits = (uint32_t)parse_number(value);
            } else if (strcmp(key, "instruction_alignment") == 0) {
                definition->instruction_alignment =
                    (uint32_t)parse_number(value);
            }
        } else if (strcmp(key, "mnemonic") == 0) {
            snprintf(instruction->mnemonic, sizeof(instruction->mnemonic),
                     "%s", value);
        } else if (strcmp(key, "class") == 0) {
            snprintf(instruction->instruction_class,
                     sizeof(instruction->instruction_class), "%s", value);
        } else if (strcmp(key, "syntax") == 0) {
            snprintf(instruction->syntax, sizeof(instruction->syntax),
                     "%s", value);
        } else if (strcmp(key, "width") == 0) {
            instruction->width = (unsigned)parse_number(value);
        } else if (strcmp(key, "match") == 0) {
            char copy[128];
            snprintf(copy, sizeof(copy), "%s", value);
            char *slash = strchr(copy, '/');
            if (slash != NULL) {
                *slash = '\0';
                instruction->match_mask = (uint32_t)strtoul(copy, NULL, 0);
                instruction->match_value = (uint32_t)strtoul(slash + 1, NULL, 0);
            }
        } else if (strcmp(key, "field") == 0) {
            if (instruction->field_count < ISA_MAX_FIELDS) {
                ISAField *field =
                    &instruction->fields[instruction->field_count];
                memset(field, 0, sizeof(*field));
                if (parse_field(field, value) == 0) {
                    instruction->field_count++;
                }
            }
        }
    }
    fclose(file);
    if (definition->instruction_count == 0) {
        return -1;
    }
    if (strcmp(definition->endianness, "little") != 0 &&
        strcmp(definition->endianness, "big") != 0) {
        return -1;
    }
    if (definition->address_bits == 0 ||
        definition->instruction_alignment == 0) {
        return -1;
    }
    for (unsigned i = 0; i < definition->instruction_count; i++) {
        ISAInstruction *instruction = &definition->instructions[i];
        if (instruction->width != 8 && instruction->width != 16 &&
            instruction->width != 32 && instruction->width != 64) {
            return -1;
        }
        if ((instruction->match_value & instruction->match_mask) !=
            instruction->match_value) {
            return -1;
        }
        for (unsigned j = 0; j < instruction->field_count; j++) {
            ISAField *field = &instruction->fields[j];
            if (field->kind == ISA_FIELD_SUBFIELD) {
                for (unsigned k = 0; k < field->sub_count; k++) {
                    if (field->sub_high[k] >= instruction->width ||
                        field->sub_low[k] > field->sub_high[k]) {
                        return -1;
                    }
                }
            } else if (field->high >= instruction->width ||
                       field->low > field->high) {
                return -1;
            }
        }
        for (unsigned j = i + 1;
             j < definition->instruction_count;
             j++) {
            ISAInstruction *other = &definition->instructions[j];
            if (instruction->width == other->width &&
                instruction->match_mask == other->match_mask &&
                instruction->match_value == other->match_value) {
                return -1;
            }
        }
    }
    return 0;
}

static int parse_register(const ISADefinition *definition,
                          const char *text)
{
    for (unsigned i = 0; i < definition->register_count; i++) {
        if (strcmp(definition->registers[i].name, text) == 0) {
            return (int)definition->registers[i].index;
        }
    }
    return -1;
}

static uint32_t extract_field(uint32_t instruction, const ISAField *field)
{
    if (field->kind == ISA_FIELD_SUBFIELD) {
        if (field->sub_count == 3) {
            uint32_t i = (instruction &
                          field_mask(field->sub_high[0],
                                     field->sub_low[0])) >>
                         field->sub_low[0];
            uint32_t imm3 = (instruction &
                             field_mask(field->sub_high[1],
                                        field->sub_low[1])) >>
                            field->sub_low[1];
            uint32_t imm8 = (instruction &
                             field_mask(field->sub_high[2],
                                        field->sub_low[2])) >>
                            field->sub_low[2];
            return (i << 11) | (imm3 << 8) | imm8;
        }
        uint32_t value = 0;
        for (unsigned i = 0; i < field->sub_count; i++) {
            unsigned source_high = field->sub_high[i];
            unsigned source_low = field->sub_low[i];
            unsigned width = source_high - source_low + 1;
            uint32_t part = (instruction &
                             field_mask(source_high, source_low)) >>
                             source_low;
            value = (value << width) | part;
        }
        return value;
    }
    return (instruction & field_mask(field->high, field->low)) >> field->low;
}

static void insert_field(uint32_t *instruction,
                         const ISAField *field,
                         uint32_t value)
{
    if (field->kind == ISA_FIELD_SUBFIELD) {
        if (field->sub_count == 3) {
            uint32_t i = (value >> 11) & 1u;
            uint32_t imm3 = (value >> 8) & 7u;
            uint32_t imm8 = value & 0xffu;
            uint32_t mask = field_mask(field->sub_high[0],
                                       field->sub_low[0]);
            *instruction = (*instruction & ~mask) |
                           ((i << field->sub_low[0]) & mask);
            mask = field_mask(field->sub_high[1],
                              field->sub_low[1]);
            *instruction = (*instruction & ~mask) |
                           ((imm3 << field->sub_low[1]) & mask);
            mask = field_mask(field->sub_high[2],
                              field->sub_low[2]);
            *instruction = (*instruction & ~mask) |
                           ((imm8 << field->sub_low[2]) & mask);
            return;
        }
        return;
    }
    uint32_t mask = field_mask(field->high, field->low);
    *instruction = (*instruction & ~mask) |
                   ((value << field->low) & mask);
}

static char *next_operand(char **cursor)
{
    char *operand = *cursor;
    while (*operand != '\0' && isspace((unsigned char)*operand)) {
        operand++;
    }
    char *comma = strchr(operand, ',');
    if (comma != NULL) {
        *comma = '\0';
        *cursor = comma + 1;
    } else {
        *cursor = operand + strlen(operand);
    }
    trim(operand);
    return operand;
}

static int candidate_operands_match(const ISADefinition *definition,
                                    const ISAInstruction *candidate,
                                    char *operand_text)
{
    char operands[512];
    snprintf(operands, sizeof(operands), "%s", operand_text);
    char *cursor = operands;
    for (unsigned i = 0; i < candidate->field_count; i++) {
        const ISAField *field = &candidate->fields[i];
        if (field->kind == ISA_FIELD_FIXED) {
            continue;
        }
        char *operand = next_operand(&cursor);
        if (*operand == '#') {
            operand++;
        }
        if (field->kind == ISA_FIELD_REGISTER) {
            if (parse_register(definition, operand) < 0) {
                return 0;
            }
        } else {
            char *end;
            if (field->kind == ISA_FIELD_PC_RELATIVE) {
                strtoul(operand, &end, 0);
                if (*end != '\0') {
                    if (!isalpha((unsigned char)*operand) &&
                        *operand != '_' && *operand != '.') {
                        return 0;
                    }
                }
            } else if (field->kind == ISA_FIELD_SIGNED_IMMEDIATE ||
                       field->kind == ISA_FIELD_SCALED_IMMEDIATE) {
                strtol(operand, &end, 0);
                if (*end != '\0') {
                    return 0;
                }
            } else {
                strtoul(operand, &end, 0);
                if (*end != '\0') {
                    return 0;
                }
            }
        }
    }
    return 1;
}

int isa_encode(const ISADefinition *definition,
               FILE *input,
               FILE *output)
{
    char line[512];
    char label_names[128][ISA_MAX_NAME];
    uint64_t label_addresses[128];
    unsigned label_count = 0;
    uint64_t address = 0;
    /* First pass: verify that every source line is declaratively defined.
       This prevents a partial binary when the generic parser reaches an
       unsupported instruction and a plugin-specific fallback is used. */
    while (fgets(line, sizeof(line), input) != NULL) {
        trim(line);
        if (line[0] == '\0') {
            continue;
        }
        char *colon = strchr(line, ':');
        if (colon != NULL) {
            *colon = '\0';
            trim(line);
            if (line[0] == '\0' || label_count >= 128) {
                return -1;
            }
            for (unsigned label = 0; label < label_count; label++) {
                if (strcmp(label_names[label], line) == 0) {
                    if (fseek(input, 0, SEEK_SET) != 0) return -1;
                    return -2;
                }
            }
            if (label_count < 128) {
                size_t label_length = strlen(line);
                if (label_length >= ISA_MAX_NAME) {
                    label_length = ISA_MAX_NAME - 1;
                }
                memcpy(label_names[label_count], line, label_length);
                label_names[label_count][label_length] = '\0';
                label_addresses[label_count] = address;
                label_count++;
            }
            continue;
        }
        char *operand_text = strchr(line, ' ');
        if (operand_text != NULL) {
            *operand_text = '\0';
            operand_text++;
        } else {
            operand_text = "";
        }
        unsigned operand_count = operand_text[0] != '\0' ? 1 : 0;
        for (char *comma = operand_text; *comma != '\0'; comma++) {
            if (*comma == ',') {
                operand_count++;
            }
        }
        const ISAInstruction *found = NULL;
        for (unsigned i = 0; i < definition->instruction_count; i++) {
            if (strcmp(line, definition->instructions[i].mnemonic) == 0 &&
                definition->instructions[i].field_count == operand_count &&
                candidate_operands_match(definition,
                                         &definition->instructions[i],
                                         operand_text)) {
                found = &definition->instructions[i];
                break;
            }
        }
        if (!found) {
            if (fseek(input, 0, SEEK_SET) != 0) {
                return -1;
            }
            address = 0;
            return -2;
        }
        address += found->width / 8;
    }
    if (fseek(input, 0, SEEK_SET) != 0) {
        return -1;
    }
    address = 0;

    while (fgets(line, sizeof(line), input) != NULL) {
        trim(line);
        if (line[0] == '\0') {
            continue;
        }
        if (strchr(line, ':') != NULL &&
            isalpha((unsigned char)line[0])) {
            continue;
        }

        char *operand_text = strchr(line, ' ');
        if (operand_text != NULL) {
            *operand_text = '\0';
            operand_text++;
        } else {
            operand_text = "";
        }

        const ISAInstruction *found = NULL;
        unsigned operand_count = 0;
        if (operand_text[0] != '\0') {
            operand_count = 1;
            for (char *comma = operand_text; *comma != '\0'; comma++) {
                if (*comma == ',') {
                    operand_count++;
                }
            }
        }
        for (unsigned i = 0; i < definition->instruction_count; i++) {
            if (strcmp(line, definition->instructions[i].mnemonic) == 0 &&
                definition->instructions[i].field_count == operand_count &&
                candidate_operands_match(definition,
                                         &definition->instructions[i],
                                         operand_text)) {
                found = &definition->instructions[i];
                break;
            }
        }
        if (found == NULL) {
            return -2;
        }

        uint32_t encoding = found->match_value;
        char *cursor = operand_text;
        for (unsigned i = 0; i < found->field_count; i++) {
            const ISAField *field = &found->fields[i];
            if (field->kind == ISA_FIELD_FIXED) {
                continue;
            }
            char *operand = next_operand(&cursor);
            if (*operand == '#') {
                operand++;
            }
            uint32_t value;
            if (field->kind == ISA_FIELD_REGISTER) {
                int register_index = parse_register(definition, operand);
                if (register_index < 0) {
                    return -1;
                }
                value = (uint32_t)register_index;
            } else if (field->kind == ISA_FIELD_PC_RELATIVE) {
                char *end;
                value = (uint32_t)strtoul(operand, &end, 0);
                if (*end != '\0') {
                    uint64_t target_address = UINT64_MAX;
                    for (unsigned label = 0; label < label_count; label++) {
                        if (strcmp(label_names[label], operand) == 0) {
                            target_address = label_addresses[label];
                            break;
                        }
                    }
                    if (target_address == UINT64_MAX) {
                        return -1;
                    }
                    int64_t delta = (int64_t)target_address -
                                    (int64_t)(address + 4);
                    if (delta % 2 != 0 ||
                        !field_value_fits(field, delta / 2)) {
                        return -1;
                    }
                    value = (uint32_t)(delta / 2);
                }
            } else if (field->kind == ISA_FIELD_SIGNED_IMMEDIATE) {
                char *end;
                long signed_value = strtol(operand, &end, 0);
                if (*end != '\0') return -1;
                if (!field_value_fits(field, signed_value)) return -1;
                value = (uint32_t)signed_value;
            } else if (field->kind == ISA_FIELD_SCALED_IMMEDIATE) {
                char *end;
                long scaled_value = strtol(operand, &end, 0);
                if (*end != '\0' ||
                    field->scale == 0 ||
                    scaled_value % field->scale != 0) {
                    return -1;
                }
                if (!field_value_fits(field, scaled_value / field->scale)) {
                    return -1;
                }
                value = (uint32_t)(scaled_value / field->scale);
            } else {
                char *end;
                unsigned long parsed = strtoul(operand, &end, 0);
                if (*end != '\0') {
                    return -1;
                }
                if (!field_value_fits(field, (int64_t)parsed)) return -1;
                value = (uint32_t)parsed;
            }
            insert_field(&encoding, field, value);
        }
        if (found->width == 32) {
            if (strcmp(definition->endianness, "little") == 0) {
                uint32_t first_half = encoding & 0xffffu;
                uint32_t second_half = encoding >> 16;
                unsigned char bytes[4] = {
                    (unsigned char)first_half,
                    (unsigned char)(first_half >> 8),
                    (unsigned char)second_half,
                    (unsigned char)(second_half >> 8)
                };
                if (fwrite(bytes, 1, sizeof(bytes), output) != sizeof(bytes)) {
                    return -1;
                }
            } else {
                unsigned char bytes[4] = {
                    (unsigned char)(encoding >> 24),
                    (unsigned char)(encoding >> 16),
                    (unsigned char)(encoding >> 8),
                    (unsigned char)encoding
                };
                if (fwrite(bytes, 1, sizeof(bytes), output) != sizeof(bytes)) {
                    return -1;
                }
            }
        } else if (strcmp(definition->endianness, "little") == 0) {
            unsigned char bytes[2] = {
                (unsigned char)encoding,
                (unsigned char)(encoding >> 8)
            };
            if (fwrite(bytes, 1, sizeof(bytes), output) != sizeof(bytes)) {
                return -1;
            }
        } else if (fwrite(&encoding, 2, 1, output) != 1) {
            return -1;
        }
        address += found->width / 8;
    }
    return 0;
}

static int read_encoded_word(const ISADefinition *definition,
                             FILE *input,
                             uint32_t *instruction,
                             unsigned *width)
{
    unsigned char first[2];
    if (fread(first, 1, 2, input) != 2) {
        if (ferror(input)) {
            return -1;
        }
        return 0;
    }

    uint32_t first_half;
    if (strcmp(definition->endianness, "little") == 0) {
        first_half = (uint32_t)first[0] |
                     ((uint32_t)first[1] << 8);
    } else {
        first_half = ((uint32_t)first[0] << 8) |
                     (uint32_t)first[1];
    }
    for (unsigned i = 0; i < definition->instruction_count; i++) {
        const ISAInstruction *candidate = &definition->instructions[i];
        if (candidate->width == 16 &&
            (first_half & candidate->match_mask) == candidate->match_value) {
            *instruction = first_half;
            *width = 16;
            return 1;
        }
    }

    for (unsigned i = 0; i < definition->instruction_count; i++) {
        const ISAInstruction *candidate = &definition->instructions[i];
        if (candidate->width != 32) {
            continue;
        }
        unsigned char second[2];
        if (fread(second, 1, 2, input) != 2) {
            if (ferror(input)) return -1;
            return -2;
        }
        uint32_t second_half;
        if (strcmp(definition->endianness, "little") == 0) {
            second_half = (uint32_t)second[0] |
                          ((uint32_t)second[1] << 8);
        } else {
            second_half = ((uint32_t)second[0] << 8) |
                          (uint32_t)second[1];
        }
        uint32_t combined = strcmp(definition->endianness, "little") == 0
            ? (second_half << 16) | first_half
            : (first_half << 16) | second_half;
        if ((combined & candidate->match_mask) == candidate->match_value) {
            *instruction = combined;
            *width = 32;
            return 1;
        }
        if (fseek(input, -2, SEEK_CUR) != 0) {
            return -1;
        }
    }
    return -2;
}

int isa_decode(const ISADefinition *definition,
               FILE *input,
               FILE *output)
{
    while (!feof(input)) {
        uint32_t instruction;
        unsigned width;
        int status = read_encoded_word(definition, input,
                                       &instruction, &width);
        if (status == 0) {
            break;
        }
        if (status < 0) {
            return status;
        }

        const ISAInstruction *found = NULL;
        for (unsigned i = 0; i < definition->instruction_count; i++) {
            const ISAInstruction *candidate = &definition->instructions[i];
            if (candidate->width != width) {
                continue;
            }
            if ((instruction & candidate->match_mask) ==
                candidate->match_value) {
                found = candidate;
                break;
            }
        }
        if (found == NULL) {
            return -2;
        }

        fprintf(output, "%s", found->mnemonic);
        for (unsigned i = 0; i < found->field_count; i++) {
            const ISAField *field = &found->fields[i];
            if (field->kind == ISA_FIELD_FIXED) {
                continue;
            }
            uint32_t value = extract_field(instruction, field);
            if (i == 0) {
                fputc(' ', output);
            } else {
                fputs(", ", output);
            }
            if (field->kind == ISA_FIELD_REGISTER) {
                const char *register_name = NULL;
                for (unsigned r = 0; r < definition->register_count; r++) {
                    if (definition->registers[r].index == value) {
                        register_name = definition->registers[r].name;
                        break;
                    }
                }
                if (register_name == NULL) {
                    fprintf(output, "r%u", value);
                } else {
                    fprintf(output, "%s", register_name);
                }
            } else if (field->kind == ISA_FIELD_SIGNED_IMMEDIATE) {
                unsigned width = field->high - field->low + 1;
                if (width < 32 && (value & (1u << (width - 1)))) {
                    int32_t signed_value =
                        (int32_t)(value | ~((1u << width) - 1u));
                    fprintf(output, "#%d", signed_value);
                } else {
                    fprintf(output, "#%u", value);
                }
            } else if (field->kind == ISA_FIELD_SCALED_IMMEDIATE) {
                fprintf(output, "#%d", (int32_t)(value * field->scale +
                                                  field->bias));
            } else {
                fprintf(output, "#0x%x", value);
            }
        }
        fputc('\n', output);
    }
    if (ferror(input)) {
        return -1;
    }
    return 0;
}
