#include <parser/expression.h>
#include <parser/declarations.h>
#include <context.h>
#include <utils/initialization.h>
#include <utils/destruction.h>
#include <utils/addition.h>
#include <utils/duplication.h>


#include <pattern_matching/sequence.h>
#include <pattern_matching/expression_builder.h>


void construct_sequence(tokenizer_t* tkzr, context_t* c, sequence_t* result, token_type_t end_type);

void parse_line(tokenizer_t* tkzr, context_t* c, expression_t* result){
  sequence_t seq;
  type_identifier_t return_type;
  sequence_init(&seq);

  if(detect_var_declaration(tkzr)){
    sequence_entry_t* next = push_entry(&seq);
    parse_var_declaration(tkzr, c);
    //int var_id = c->fn_trie.match_count - 1;
    init_sequence_expression_entry(next);
    init_expression_unsigned(next->exp, 100);
    init_type_identifier_raw_bits(next->return_type, 8);
    // init_expression_var_read(next->exp, var_id);
    // variable_declaration_t* var = variable_lookup(c, var_id);
    // copy_type_identifier(next->return_type, &var->type);
    next_token(tkzr);
  }

  construct_sequence(tkzr, c, &seq, TK_ENDLINE);
  

  build_expression(&seq, &c->fn_trie, result, &return_type, c);
  
  destroy_type_identifier(&return_type);
  sequence_destroy(&seq);
  
}

void parse_one_line_function_body(tokenizer_t* tkzr, context_t* c, expression_t* result, type_identifier_t* return_type){
  sequence_t seq;
  sequence_init(&seq);
  construct_sequence(tkzr, c, &seq, TK_KEYWORD);
  build_expression(&seq, &c->fn_trie, result, return_type, c);
  sequence_destroy(&seq);
}

void parse_expression(tokenizer_t* tkzr, context_t* c, expression_t* result, type_identifier_t* return_type){
  sequence_t seq;
  sequence_init(&seq);
  construct_sequence(tkzr, c, &seq, TK_VECTOR);
  
  build_expression(&seq, &c->fn_trie, result, return_type, c);
  //next_token(tkzr);
  sequence_destroy(&seq);
}

bool detect_type_identifier(tokenizer_t* tkzr){
  token_t* t = current_token(tkzr);
  if(t->type == TK_TYPE && t->is_open){
    return true;
  }
  else if(!((t->type == TK_VECTOR && t->is_open) || t->type == TK_NUMERIC)){
    return false;
  }
  int depth = (t->type == TK_VECTOR) ? 1 : 0;
  for(int i = 1; i < TOKEN_BUFFER_SIZE; i++){
    t = lookahead_token(tkzr, i);
    if(depth == 0){
      if(is_asterisk(t) || (t->type == TK_TYPE && t->is_open)){
        return true;
      }
    }
    if(t->type == TK_TYPE || t->type == TK_VECTOR || t->type == TK_BLOCK){
      depth += t->is_open ? 1 : -1;
    }
    if(t->type == TK_FORCE_EXP_END){
      return false;
    }
  }
  return false;
}

void parse_dimension_array(tokenizer_t* tkzr, context_t* c, dimension_array_t* result){
  *result = (dimension_array_t){.dimension_count = 0, .dimensions = NULL};
  token_t* t = current_token(tkzr);
  while(!(t->type == TK_TYPE && t->is_open)){
    if(t->type == TK_VECTOR && t->is_open){
      t = next_token(tkzr);
      expression_t* new = add_dimension(result);
      type_identifier_t return_type;
      parse_expression(tkzr, c, new, &return_type);
      //TODO: check that the return type was unsigned int
      destroy_type_identifier(&return_type);
    }
    else if(t->type == TK_NUMERIC){
      expression_t* new = add_dimension(result);
      if(t->number.type == NUM_FLOAT || t->number.type == NUM_SCI_FLOAT){
        error(c, t, E_typeid_bad_dmsn);
        init_expression_unsigned(new, 1);
      }
      else{
        init_expression_literal_token(new, t);
      }
      
    }
    else{
      error(c, t, (result->dimension_count == 0)? E_typeid_nodmsn : E_typeid_nomoredmsn);
    }
    t = next_token(tkzr);

    if(t->type == TK_TYPE && t->is_open){
      //we've reached the last dimension, move on to the type itself
      break;
    }
    else if(!is_asterisk(t)){
      error(c, t, E_typeid_no_start);
    }
    t = next_token(tkzr);
  }
}

void parse_type_identifier(tokenizer_t* tkzr, context_t* c, type_identifier_t* result){
  dimension_array_t d; 
  parse_dimension_array(tkzr, c, &d);
  next_token(tkzr);
  sequence_t seq;
  sequence_init(&seq);
  construct_sequence(tkzr, c, &seq, TK_TYPE);
  // printf("sequence: ");
  // print_sequence(&seq, c);
  // printf("\n");
  build_type_id(&seq, &c->type_trie, result, c);
  merge_dimensions(&result->dimensions, &d);
  sequence_destroy(&seq);
}

void construct_sequence(tokenizer_t* tkzr, context_t* c, sequence_t* result, token_type_t end_type){
  
  token_t* t = current_token(tkzr);
  while(t->type != TK_ENDLINE && t->type != TK_NONE){
    if(t->type == end_type && !((end_type == TK_VECTOR || end_type == TK_TYPE) && t->is_open)){
      break;
    }
    
    sequence_entry_t* next = push_entry(result);
    if(t->type == TK_FORCE_EXP_END && end_type == TK_VECTOR){
      init_sequence_gap_entry(next);
    }
    else if(t->type == TK_VECTOR && t->is_open){
      next_token(tkzr);
      init_sequence_expression_entry(next);
      parse_expression(tkzr, c, next->exp, next->return_type);
    }
    else if(t->type == TK_TYPE && t->is_open){
      init_sequence_type_identifier_entry(next);
      parse_type_identifier(tkzr, c, next->type_id);
    }
    else if(t->type == TK_NUMERIC || t->type == TK_STRING || t->type == TK_CHAR){
      init_sequence_expression_entry(next);
      init_expression_literal_token(next->exp, t);
      init_type_identifier_raw_bits(next->return_type, 8);
    }
    else if(t->type == TK_IDENTIFIER){
      init_sequence_identifier_entry(next);
      next->identifier = symbol_table_add(&c->symbols, t->content);
    }
    else{
      pop_entry(result);
      error(c, t, end_type == TK_TYPE ? E_typeid_badtoken : E_expr_badtoken);

      //Throw error (this token can't appear here)
    }

    t = next_token(tkzr);
  }
}

