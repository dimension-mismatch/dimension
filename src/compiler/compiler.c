#include <compiler/compiler.h>
#include <hash_table/hash_table.h>
#include <dimension-IR/program_builder.h>

#include <stdlib.h>


ir_value_t compile_expression(expression_t* expr, program_t* program, context_t* c, hash_table_t* var_table){
  switch(expr->type){
    case EXP_VECTOR: //TODO: handle vector expressions
      return literal_ir_value(0);
    case EXP_VALUE_LITERAL:
      switch(expr->value_literal.type){
        case VAL_STRING:
          return literal_ir_value(0);
        case VAL_CHAR:
          return literal_ir_value((uint64_t)expr->value_literal.c);
        case VAL_FLOAT:
          return literal_ir_value((uint64_t)expr->value_literal.f);
        case VAL_INT:
          return literal_ir_value((uint64_t)expr->value_literal.i);
        case VAL_UNSIGNED:
          return literal_ir_value((uint64_t)expr->value_literal.u);
      }
    case EXP_READ_VAR: {
      int* val = get_value_from_int(var_table, expr->read_var_id);
      if(!val) return literal_ir_value(0);
      return register_ir_value(*val);
    }
    case EXP_FUNCTION_CALL: {
      trie_match_result_t match = c->fn_trie.matches[expr->function_call.fn_id];

      if(match.type != MATCH_FUNCTION) return literal_ir_value(0);

      function_definition_t fn = match.fndec;
      if(!fn.is_IR) return literal_ir_value(0); //TODO: compile functions into IR

      ir_value_t* args = malloc(expr->function_call.exp_count * sizeof(ir_value_t));
      for(int i = 0; i < expr->function_call.exp_count; i++){
        args[i] = compile_expression(expr->function_call.exp_args + i, program, c, var_table);
      }
      uint16_t return_register_id;
      //TODO: don't always call functions inline
      program_call_fn_inline(program, &fn.ir, args, &return_register_id);
      free(args);
      printf("return register: %i\n", return_register_id );
      return register_ir_value(return_register_id);
    }
  }
}
program_t compile_program(block_t ast, context_t* c){
  program_t out; 
  program_init(&out);
  int_hash_table_t var_table;
  init_hash_table(&var_table);

  for(int i = pattern_trie_current_scope(&c->fn_trie); i < c->fn_trie.match_count; i++){
    trie_match_result_t match = c->fn_trie.matches[i];
    if(match.type == MATCH_VARIABLE){
      //if(fn_trie->matches[i].vardec.constant_lvl != 3){ //superconsts are not compiled as regular variables
      hash_int_value(&var_table, match.index, out.registers.count);  
      register_file_push(&out.registers); //TODO: determine size of variables
        
      //}
    }

  }

  for(int i = 0; i < ast.line_count; i++){
    compile_expression(ast.lines + i, &out, c, &var_table);
  }
  destroy_int_hash_table(&var_table);
  return out;
}