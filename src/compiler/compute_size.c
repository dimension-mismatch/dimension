#include <compiler/compute_size.h>
#include <compiler/compiler.h>

#include <dimension-IR/program_builder.h>
#include <context.h>
#include <stdlib.h>

#define UMULTIPLY_INSTR 12
#define UADD_INSTR 10
#define UMAX_INSTR 19

ir_value_t compute_type_identifier_base_size(type_identifier_t* typeid, program_t* program, context_t* context, hash_table_t* var_table){
  switch(typeid->type){
    case TYPE_ID_RAW_BITS: {
      return compile_expression(&typeid->size, program, context, var_table);
    }
    case TYPE_ID_VECTOR: {

    }
    case TYPE_ID_CALL : {
      printf("accessing type #%i\n", typeid->type_id);
      type_declaration_t* typedec = type_lookup(context, typeid->type_id);
      if(typedec->is_static_size){
        return literal_ir_value(typedec->size);
      }
      ir_value_t* args = malloc(typeid->exp_count * sizeof(ir_value_t));
      for(int i = 0; i < typeid->exp_count; i++){
        args[i] = compile_expression(typeid->exp_args + i, program, context, var_table);
      }
      uint16_t return_reg;
      program_call_fn_inline(program, &typedec->compute_size, args, &return_reg);
      free(args);
      return register_ir_value(return_reg);
    }
  }
}

ir_value_t compute_dimension_array_multiplier(dimension_array_t* array, program_t* program, context_t* context, hash_table_t* var_table){
  if(array->dimension_count == 0){
    return literal_ir_value(1);
  }
  
  ir_value_t result = compile_expression(array->dimensions, program, context, var_table);
  if(array->dimension_count == 1) return result;
  register_file_push(&program->registers);
  for(int i = 1; i < array->dimension_count; i++){
    ir_value_t a = compile_expression(array->dimensions + i, program, context, var_table);
    result = program_append_instruction_new_reg(program, UMULTIPLY_INSTR, result, a);
  }
  return result;
}

ir_value_t compute_type_identifier_size(type_identifier_t* typeid, program_t* program, context_t* context, hash_table_t* var_table){
  ir_value_t base_size = compute_type_identifier_base_size(typeid, program, context, var_table);
  if(typeid->dimensions.dimension_count == 0){
    return base_size;
  }
  ir_value_t dimension_multiplier = compute_dimension_array_multiplier(&typeid->dimensions, program, context, var_table);
  return program_append_instruction_new_reg(program, UMULTIPLY_INSTR, base_size, dimension_multiplier);
}

ir_value_t compute_type_entry_size(type_entry_t* entry, program_t* program, context_t* context, hash_table_t* var_table){

  if(!entry->is_vector){
    return compute_type_identifier_size(&entry->base, program, context, var_table);
  }

  if(entry->subvector.component_count == 0){
    return literal_ir_value(0);
  }
  uint64_t enum_data_size = 1;
  ir_value_t enum_offset = literal_ir_value(enum_data_size);
  uint8_t opcode = entry->subvector.is_enum? UMAX_INSTR : UADD_INSTR;

  ir_value_t sum = compute_type_entry_size(entry->subvector.components, program, context, var_table);
  for(int i = 1; i < entry->subvector.component_count; i++){
    ir_value_t e_n = compute_type_entry_size(entry->subvector.components + i, program, context, var_table);
    sum = program_append_instruction_new_reg(program, opcode, sum, e_n);
  }
  return entry->subvector.is_enum? program_append_instruction_new_reg(program, UADD_INSTR, enum_offset, sum) : sum;
}


void compute_size(type_declaration_t *typedec, context_t* context){
  
  typedec->is_static_size = false;
  program_init(&typedec->compute_size);
  hash_table_t var_table;
  init_hash_table(&var_table);
  register_file_push(&typedec->compute_size.registers);
  ir_value_t result = compute_type_entry_size(&typedec->entry, &typedec->compute_size, context, &var_table);
  if(result.type == VAL_LITERAL){
    destroy_program(&typedec->compute_size);
    typedec->is_static_size = true;
    typedec->size = result.data;
  }
  else{
    typedec->compute_size.root.instructions[typedec->compute_size.root.length - 1].dest_register = 0;
  }
  destroy_hash_table(&var_table);
}