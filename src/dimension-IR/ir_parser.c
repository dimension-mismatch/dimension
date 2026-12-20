#include <dimension-IR/ir_parser.h>
#include <ir_constructs.h>
#include <dimension-IR/ir_construct_utils.h>
#include <hash_table/hash_table.h>
#include <context.h>
#include <dimension-IR/registers.h>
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

decoded_identifier_t decode_identifier(char* identifier, symbol_table_t* symbols, hash_table_t* itable, register_file_t* rf){
  int* instruction = get_value_from_key(itable, identifier);
  if(instruction){
    decoded_identifier_t res = {.type = ID_INSTRUCTION, .data = *instruction};
    return res;
  }
  int name = symbol_table_add(symbols, identifier);
  int* reg = get_value_from_int(&rf->name_table, name);
  if(reg){
    decoded_identifier_t res = {.type = ID_REGISTER, .data = *reg};
    return res;
  }
  decoded_identifier_t res = {.type = ID_NOT_DEFINED, .data = name};
  return res;
}

void parse_value(tokenizer_t* tkzr, context_t* c, ir_value_t* result, hash_table_t* itable, register_file_t* rf){
  token_t* t = current_token(tkzr);
  if(t->type == TK_NUMERIC){
    result->type = VAL_LITERAL;
    //TODO: handle different immediate sizes
    result->data = t->number.int_literal;
  }
  else if(t->type == TK_IDENTIFIER){
    decoded_identifier_t id = decode_identifier(t->content, &c->symbols, itable, rf);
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

void parse_instruction(tokenizer_t* tkzr, context_t* c, instruction_t* result, hash_table_t* itable, register_file_t* rf){
  token_t* t = current_token(tkzr);
  if(t->type != TK_IDENTIFIER){
    error(c, t, E_IR_noid);
    return;
  }
  decoded_identifier_t id = decode_identifier(t->content, &c->symbols, itable, rf);
  if(id.type == ID_INSTRUCTION){
    result->dest_register = -1;
    t = next_token(tkzr);
  }
  else{
    if(id.type == ID_REGISTER){
      result->dest_register = id.data;
    }
    else{
      result->dest_register = rf->count;
      register_file_push_named(rf, id.data);
    }

    t = next_token(tkzr);

    if(t->type != TK_IDENTIFIER || t->length != 1 || t->content[0] != '='){
      error(c, t, E_IR_noeq);
    }

    t = next_token(tkzr);
    if(t->type != TK_IDENTIFIER){
      error(c, t, E_IR_badinstr);

    }
    decoded_identifier_t instr_id = decode_identifier(t->content, &c->symbols, itable, rf);
    if(instr_id.type != ID_INSTRUCTION){
      error(c, t, E_IR_badinstr);
    }
    result->opcode = instr_id.data;
    t = next_token(tkzr);
  }
  parse_value(tkzr, c, &result->a1, itable, rf);
  t = next_token(tkzr);
  if(t->type == TK_FORCE_EXP_END){
    t = next_token(tkzr);
  }
  parse_value(tkzr, c, &result->a2, itable, rf);
}

void parse_ir_block(tokenizer_t* tkzr, context_t* c, ir_block_t* result, hash_table_t* itable, register_file_t* reg_array){
  token_t* t = current_token(tkzr);
  result->length = 0;
  result->instructions = NULL;
  result->multiplier.type = VAL_LITERAL;
  result->multiplier.data = 1;
  while(t->type != TK_IR && !(t->type == TK_BLOCK && !t->is_open) && t->type != TK_NONE){
    instruction_t instruction;
    parse_instruction(tkzr, c, &instruction, itable, reg_array);
    result->length++;
    result->instructions = realloc(result->instructions, result->length * sizeof(instruction_t));
    result->instructions[result->length - 1] = instruction;
    t = next_token(tkzr);
  }

}

void parse_ir(tokenizer_t* tkzr, context_t* c, program_t* result){
  hash_table_t instruction_table;
  init_hash_table_from_array(&instruction_table, instruction_names, instruction_count);

  hash_table_t label_table;
  init_hash_table(&label_table);

  register_file_t* r = &result->registers;
  register_file_init(r);
  for(int i = pattern_trie_current_scope(&c->fn_trie); i < c->fn_trie.match_count; i++){
    if(c->fn_trie.matches[i].type == MATCH_VARIABLE){
      int name = c->fn_trie.matches[i].vardec.var_name;
      register_file_push_named(r, name);
      printf("%s\n", symbol_table_lookup(&c->symbols, name));
    }
  }
  
  parse_ir_block(tkzr, c, &result->root, &instruction_table, &result->registers);

  destroy_hash_table(&instruction_table);
  destroy_hash_table(&label_table);
}

