#pragma once
#include <stdint.h>
#include <hash_table/hash_table.h>

typedef enum ir_value_type{
  VAL_REGISTER,
  VAL_LITERAL,
}ir_value_type_t;

typedef struct ir_value{
  ir_value_type_t type;
  uint64_t data;
} ir_value_t;

struct ir_block;
typedef struct instruction{
  uint64_t dest_register;
  uint8_t opcode;
  ir_value_t a1;
  ir_value_t a2;
}instruction_t;

typedef struct program{
  uint32_t length;
  uint32_t array_size;
  instruction_t* instructions;
  uint64_t reg_count;
  int_hash_table_t reg_table;
  uint16_t argument_count;
}program_t;

void program_init(program_t* program);

ir_value_t add_register(program_t* program);

ir_value_t add_named_register(program_t* program, int name);

instruction_t* push_instruction(program_t* program);

void program_append_instruction(program_t* program, uint8_t opcode, ir_value_t arg1, ir_value_t arg2, uint16_t dest_reg);

ir_value_t program_append_instruction_new_reg(program_t *program, uint8_t opcode, ir_value_t arg1, ir_value_t arg2);

ir_value_t program_call_fn_inline(program_t* program, program_t* function, ir_value_t* arg_registers);

void destroy_program(program_t* program);

ir_value_t literal_ir_value(uint64_t value);

ir_value_t register_ir_value(uint64_t register_id);