#include <compiler/compute_size.h>
#include <compiler/compiler.h>

#include <dimension-IR/program.h>
#include <dimension-IR/constant_folding.h>
#include <context.h>
#include <dimension-IR/instruction_names.h>


ir_value_t compute_type_identifier_base_size(type_identifier_t* typeid, program_t* program, context_t* context, hash_table_t* var_table){
  switch(typeid->type){
    case TYPE_ID_RAW_BITS: {
      return compile_expression(&typeid->size, program, context, var_table);
    }
    case TYPE_ID_VECTOR: {
      //todo: compute vector sizes
      return literal_ir_value(0);
    }
    case TYPE_ID_CALL : {
      type_declaration_t* typedec = type_lookup(context, typeid->type_id);
      if(typedec->is_static_size){
        return literal_ir_value(typedec->size);
      }
      ir_value_t args[typeid->exp_count];
      for(int i = 0; i < typeid->exp_count; i++){
        args[i] = compile_expression(typeid->exp_args + i, program, context, var_table);
      }
      return program_call_fn_inline(program, &typedec->compute_size, args);
    }
    case TYPE_ID_PARAM: {
      //This can't be done. Functions need to be recompiled for each possible value of the parameter type
      return literal_ir_value(0);
    }
  }
}

ir_value_t compute_dimension_array_multiplier(dimension_array_t* array, program_t* program, context_t* context, hash_table_t* var_table){
  if(array->dimension_count == 0){
    return literal_ir_value(1);
  }
  
  ir_value_t result = compile_expression(array->dimensions, program, context, var_table);
  if(array->dimension_count == 1) return result;
  
  for(int i = 1; i < array->dimension_count; i++){
    ir_value_t a = compile_expression(array->dimensions + i, program, context, var_table);
    result = program_append_instruction_new_reg(program, I_u_times, result, a);
  }
  return result;
}

ir_value_t compute_type_identifier_size(type_identifier_t* typeid, program_t* program, context_t* context, hash_table_t* var_table){
  ir_value_t base_size = compute_type_identifier_base_size(typeid, program, context, var_table);
  if(typeid->dimensions.dimension_count == 0){
    return base_size;
  }
  ir_value_t dimension_multiplier = compute_dimension_array_multiplier(&typeid->dimensions, program, context, var_table);
  return program_append_instruction_new_reg(program, I_u_times, base_size, dimension_multiplier);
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
  uint8_t opcode = entry->subvector.is_enum? I_u_max : I_u_plus;

  ir_value_t sum = compute_type_entry_size(entry->subvector.components, program, context, var_table);
  for(int i = 1; i < entry->subvector.component_count; i++){
    ir_value_t e_n = compute_type_entry_size(entry->subvector.components + i, program, context, var_table);
    sum = program_append_instruction_new_reg(program, opcode, sum, e_n);
  }
  return entry->subvector.is_enum? program_append_instruction_new_reg(program, I_u_plus, enum_offset, sum) : sum;
}


void compute_size(type_declaration_t *typedec, context_t* c){
  
  typedec->is_static_size = false;
  program_t* p = &typedec->compute_size;
  program_init(p);
  hash_table_t var_table;
  init_hash_table(&var_table);

  for(int i = variable_table_current_scope(&c->var_table); i < c->var_table.match_count; i++){
    if(!c->var_table.matches[i].is_field){
      int name = c->var_table.matches[i].vardec->var_name;
      add_named_register(p, name);
    }
  }
  p->argument_count = p->reg_count;

  ir_value_t result = compute_type_entry_size(&typedec->entry, p, c, &var_table);
  if(result.type == VAL_REGISTER){
    p->instructions[p->length - 1].dest_register = -2;
    result = constant_fold_program(p);
  }
  
  if(result.type == VAL_LITERAL){
    destroy_program(p);
    typedec->is_static_size = true;
    typedec->size = result.data;
  }
  destroy_int_hash_table(&var_table);
}