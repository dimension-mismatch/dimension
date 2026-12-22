#include <dimension-IR/ir_parser.h>
#include <dimension-IR/instruction_names.h>
#include <hash_table/hash_table.h>
#include <context.h>

void parse_value(tokenizer_t* tkzr, context_t* c, ir_value_t* result, int_hash_table_t* reg_table){
  token_t* t = current_token(tkzr);
  if(t->type == TK_NUMERIC){
    result->type = VAL_LITERAL;
    //TODO: handle different immediate sizes
    result->data = t->number.int_literal;
  }
  else if(t->type == TK_IDENTIFIER){
    int name = symbol_table_add(&c->symbols, t->content);
    uint64_t* reg = get_value_from_int(reg_table, name);
    if(!reg){
      error(c, t, E_IR_badreg);
      *result = literal_ir_value(0);
      return;
    }
    result->type = VAL_REGISTER;
    result->data = *reg;
  }
  else{
    error(c, t, E_IR_badid);
  }
}

void parse_instruction(tokenizer_t* tkzr, context_t* c, instruction_t* result, program_t* program){
  token_t* t = current_token(tkzr);


  if(t->type == TK_INSTRUCTION){
    result->dest_register = -1;
    result->opcode = t->keyword_id;
    t = next_token(tkzr);
  }
  else{
    if(t->type != TK_IDENTIFIER){
      error(c, t, E_IR_noid);
      *result = (instruction_t){.opcode = I_nop};
      return;
    }
    int name = symbol_table_add(&c->symbols, t->content);
    uint64_t* reg = get_value_from_int(&program->reg_table, name);
    if(reg){
      result->dest_register = *reg;
    }
    else{
      result->dest_register = add_named_register(program, name).data;
    }

    t = next_token(tkzr);

    if(t->type != TK_ASSIGNMENT){
      error(c, t, E_IR_noeq);
    }

    t = next_token(tkzr);

    if(t->type != TK_INSTRUCTION){
      error(c, t, E_IR_badinstr);
    }
    result->opcode = t->keyword_id;
    t = next_token(tkzr);
  }
  parse_value(tkzr, c, &result->a1, &program->reg_table);
  t = next_token(tkzr);
  if(t->type == TK_FORCE_EXP_END){
    t = next_token(tkzr);
  }
  parse_value(tkzr, c, &result->a2,  &program->reg_table);
}



void parse_ir(tokenizer_t* tkzr, context_t* c, program_t* result){
  hash_table_t label_table;
  init_hash_table(&label_table);
  program_init(result);

  for(int i = pattern_trie_current_scope(&c->fn_trie); i < c->fn_trie.match_count; i++){
    if(c->fn_trie.matches[i].type == MATCH_VARIABLE){
      int name = c->fn_trie.matches[i].vardec.var_name;
      add_named_register(result, name);
    }
  }
  result->argument_count = result->reg_count;

  token_t* t = current_token(tkzr);
  while(t->type != TK_IR && !(t->type == TK_BLOCK && !t->is_open) && t->type != TK_NONE){
    parse_instruction(tkzr, c, push_instruction(result), result);
    t = next_token(tkzr);
  }
  if(result->length > 0) result->instructions[result->length - 1].dest_register = -2;
  destroy_hash_table(&label_table);
}

