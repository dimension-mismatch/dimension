#include <dimension-IR/ir_parser.h>
#include <dimension-IR/instruction_names.h>
#include <hash_table/hash_table.h>
#include <context.h>

#include <stdio.h>
#include <stdlib.h>


typedef enum identifier_meaning{
  ID_REGISTER,
  ID_INSTRUCTION,
  ID_NOT_DEFINED
}identifier_meaning_t;

typedef struct decoded_identifier{
  identifier_meaning_t type;
  uint16_t data;
}decoded_identifier_t;

decoded_identifier_t decode_identifier(char* identifier, symbol_table_t* symbols, hash_table_t* itable, hash_table_t* reg_table){
  uint64_t* instruction = get_value_from_key(itable, identifier);
  if(instruction){
    decoded_identifier_t res = {.type = ID_INSTRUCTION, .data = *instruction};
    return res;
  }
  int name = symbol_table_add(symbols, identifier);
  uint64_t* reg = get_value_from_int(reg_table, name);
  if(reg){
    decoded_identifier_t res = {.type = ID_REGISTER, .data = *reg};
    return res;
  }
  decoded_identifier_t res = {.type = ID_NOT_DEFINED, .data = name};
  return res;
}

void parse_value(tokenizer_t* tkzr, context_t* c, ir_value_t* result, hash_table_t* itable, hash_table_t* reg_table){
  token_t* t = current_token(tkzr);
  if(t->type == TK_NUMERIC){
    result->type = VAL_LITERAL;
    //TODO: handle different immediate sizes
    result->data = t->number.int_literal;
  }
  else if(t->type == TK_IDENTIFIER){
    decoded_identifier_t id = decode_identifier(t->content, &c->symbols, itable, reg_table);
    if(id.type == ID_INSTRUCTION){
      error(c, t, E_IR_badid);
    }
    if(id.type == ID_NOT_DEFINED){
      error(c, t, E_IR_badreg);
    }
    result->type = VAL_REGISTER;
    result->data = id.data;
  }
}

void parse_instruction(tokenizer_t* tkzr, context_t* c, instruction_t* result, hash_table_t* itable, program_t* program){
  token_t* t = current_token(tkzr);
  if(t->type != TK_IDENTIFIER){
    error(c, t, E_IR_noid);
    return;
  }
  decoded_identifier_t id = decode_identifier(t->content, &c->symbols, itable, &program->reg_table);
  if(id.type == ID_INSTRUCTION){
    result->dest_register = -1;
    t = next_token(tkzr);
  }
  else{
    if(id.type == ID_REGISTER){
      result->dest_register = id.data;
    }
    else{
      result->dest_register = add_named_register(program, id.data).data;
    }

    t = next_token(tkzr);

    if(t->type != TK_IDENTIFIER || t->length != 1 || t->content[0] != '='){
      error(c, t, E_IR_noeq);
    }

    t = next_token(tkzr);
    if(t->type != TK_IDENTIFIER){
      error(c, t, E_IR_badinstr);

    }
    decoded_identifier_t instr_id = decode_identifier(t->content, &c->symbols, itable, &program->reg_table);
    if(instr_id.type != ID_INSTRUCTION){
      error(c, t, E_IR_badinstr);
    }
    result->opcode = instr_id.data;
    t = next_token(tkzr);
  }
  parse_value(tkzr, c, &result->a1, itable, &program->reg_table);
  t = next_token(tkzr);
  if(t->type == TK_FORCE_EXP_END){
    t = next_token(tkzr);
  }
  parse_value(tkzr, c, &result->a2, itable, &program->reg_table);
}



void parse_ir(tokenizer_t* tkzr, context_t* c, program_t* result){
  hash_table_t instruction_table;
  init_hash_table_from_array(&instruction_table, instruction_names, instruction_count);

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
    parse_instruction(tkzr, c, push_instruction(result), &instruction_table, result);
    t = next_token(tkzr);
  }
  result->instructions[result->length - 1].dest_register = -2;
  destroy_hash_table(&instruction_table);
  destroy_hash_table(&label_table);
}

