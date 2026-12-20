#include <dimension-IR/program.h>
#include <hash_table/hash_table.h>
#include <dimension-IR/ir_printing.h>

#include <dimension-IR/ir_evaluation.h>
#include <stdlib.h>
#include <stdio.h>

ir_value_t literal_ir_value(uint64_t value){
  ir_value_t result = {.type = VAL_LITERAL, .data = value};
  return result;
}

ir_value_t register_ir_value(uint64_t register_id){
  ir_value_t result = {.type = VAL_REGISTER, .data = register_id};
  return result;
}

void program_init(program_t* program){
  *program = (program_t){.array_size = 1, .instructions = malloc(sizeof(instruction_t))};
  init_hash_table(&program->reg_table);
}

void resize_program(program_t* program, int amt){
  program->length += amt;
  while(program->array_size < program->length){
    program->array_size *= 2;
  }
  program->instructions = realloc(program->instructions, program->array_size * sizeof(instruction_t));
}

instruction_t* push_instruction(program_t* program){
  resize_program(program, 1);
  return program->instructions + program->length - 1;
}

ir_value_t add_register(program_t* program){
  return (ir_value_t){.type = VAL_REGISTER, .data = program->reg_count++};
}

ir_value_t add_named_register(program_t* program, int name){
  hash_int_value(&program->reg_table, name, program->reg_count);
  return add_register(program);
}

void program_append_instruction(program_t *program, uint8_t opcode, ir_value_t arg1, ir_value_t arg2, uint16_t dest_reg){
  *push_instruction(program) = (instruction_t){.opcode = opcode, .a1 = arg1, .a2 = arg2, .dest_register = dest_reg};
}

ir_value_t program_append_instruction_new_reg(program_t *program, uint8_t opcode, ir_value_t arg1, ir_value_t arg2){
  if(arg1.type == VAL_LITERAL && arg2.type == VAL_LITERAL){
    ir_value_t result = {.type = VAL_LITERAL};
    result.data = evaluate_instruction(opcode, arg1.data, arg2.data);
    return result;
  }
  ir_value_t result = add_register(program);
  program_append_instruction(program, opcode, arg1, arg2, result.data);
  return result;
}

void update_operand(ir_value_t* operand, ir_value_t* arg_registers, int reg_offset, int arg_count){
  if(operand->type == VAL_REGISTER){
    if(operand->data < arg_count){
      *operand = arg_registers[operand->data];
    }
    else{
      operand->data += reg_offset;
    }
  }
}
instruction_t translate_instruction(instruction_t instr, ir_value_t* arg_registers, int reg_offset, int arg_count){
  instruction_t new = instr;
  update_operand(&new.a1, arg_registers, reg_offset, arg_count);
  update_operand(&new.a2, arg_registers, reg_offset, arg_count);
  if(new.dest_register != -1 && new.dest_register != -2) new.dest_register += reg_offset;
  return new; 
}

ir_value_t program_call_fn_inline(program_t *program, program_t *function, ir_value_t *arg_registers){
  int64_t reg_offset = program->reg_count - function->argument_count;
  int oldc = program->length;
  resize_program(program, function->length);
  print_program(function);
  for(int i = 0, j = oldc; i < function->length; i++, j++){
    program->instructions[j] = translate_instruction(function->instructions[i], arg_registers,  reg_offset, function->argument_count);
  }

  ir_value_t returnval = add_register(program);
  program->instructions[program->length - 1].dest_register = returnval.data; 
  return returnval;
}


void destroy_program(program_t* program){
  free(program->instructions);
  destroy_int_hash_table(&program->reg_table);
}