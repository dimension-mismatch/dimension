#include <parser/parser.h>
#include <parser/declarations.h>
#include <parser/expression.h>

#include <constructs.h>

#include <utils/addition.h>
#include <utils/printing.h>

#include <dimension-IR/ir_printing.h>

#include <stdio.h>

enum parse_type{
  PARSE_NONE,
  PARSE_LINE,
  PARSE_FN,
  PARSE_TYPE
};

void print_last(enum parse_type last, context_t* c, block_t* b){
  switch(last){
    case PARSE_NONE:
      break;
    case PARSE_LINE:
      print_expression(b->lines + b->line_count -1, c);
      break;
    case PARSE_FN:{
      function_definition_t* fn = &c->fn_trie.matches[c->fn_trie.match_count - 1].fndec;
      print_function_definition(fn, c);
      printf("\n DOES:");
      if(fn->is_IR){
        print_program(&fn->ir);
      }
      break;
    }
    case PARSE_TYPE: {
      type_declaration_t* t = &c->type_trie.matches[c->type_trie.match_count - 1].typedec;
      print_type_declaration(t, c);
      if(!t->is_static_size){
        print_program(&t->compute_size);
      }
      
      break;
    }
  } 
}

void read_until(tokenizer_t* tkzr, context_t* c, block_t* result, token_type_t end_type){
  *result = (block_t){.line_count = 0, .lines = NULL};
  token_t* t = current_token(tkzr);
  context_scope_in(c);
  symbol_table_scope_in(&c->symbols);
  variable_table_scope_in(&c->var_table);
  enum parse_type last;

  while(t->type != TK_NONE && t->type != end_type){
    if(t->type == TK_DIRECTIVE){
      switch(t->keyword_id){
        case 0:
          print_context(c);
          break;
        case 1:
          print_last(last, c, result);
          break;
        case 2:
          print_block(result, c);
          break;
        default:
          printf("directive #%i not implemented\n", t->keyword_id);
          break;
      }
      printf("\n");
    }
    else if(detect_fn_declaration(tkzr)){
      last = PARSE_FN;
      parse_fn_declaration(tkzr, c);
    }
    else if(detect_type_declaration(tkzr)){
      last = PARSE_TYPE;
      parse_type_declaration(tkzr, c);
    }
    else{
      last = PARSE_LINE;
      expression_t* line = add_line(result);
      parse_line(tkzr, c, line);
    }
    t = next_token(tkzr);
    
  }
  context_scope_out(c);
  symbol_table_scope_out(&c->symbols);
  variable_table_scope_out(&c->var_table);
}

void parse_file(tokenizer_t* tkzr, context_t* c, block_t* result){
  read_until(tkzr, c, result, TK_NONE);
  
  
}

void parse_block(tokenizer_t* tkzr, context_t* c, block_t* result){
  read_until(tkzr, c, result, TK_BLOCK);
}