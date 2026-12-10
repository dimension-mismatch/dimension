#include <parser/parser.h>
#include <parser/declarations.h>
#include <parser/expression.h>

#include <constructs.h>

#include <utils/addition.h>

#include <stdio.h>

void read_until(tokenizer_t* tkzr, context_t* c, block_t* result, token_type_t end_type){
  *result = (block_t){.line_count = 0, .lines = NULL};
  token_t* t = current_token(tkzr);
  context_scope_in(c);
  symbol_table_scope_in(&c->symbols);

  while(t->type != TK_NONE && t->type != end_type){
    if(t->type == TK_KEYWORD && t->keyword_id == 9){
      print_context(c);
    }
    else if(detect_fn_declaration(tkzr)){
      parse_fn_declaration(tkzr, c);
    }
    else if(detect_type_declaration(tkzr)){
      parse_type_declaration(tkzr, c);
    }
    else{
      expression_t* line = add_line(result);
      parse_line(tkzr, c, line);
    }
    t = next_token(tkzr);
    
  }
  context_scope_out(c);
  symbol_table_scope_out(&c->symbols);
}

void parse_file(tokenizer_t* tkzr, context_t* c, block_t* result){
  read_until(tkzr, c, result, TK_NONE);
  
  
}

void parse_block(tokenizer_t* tkzr, context_t* c, block_t* result){
  read_until(tkzr, c, result, TK_BLOCK);
}