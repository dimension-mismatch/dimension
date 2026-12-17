#include <parser/pattern.h>

#include <parser/declarations.h>
#include <parser/expression.h>
#include <context.h>
#include <utils/initialization.h>
#include <utils/addition.h>
#include <utils/destruction.h>
#include <utils/duplication.h>


#include <pattern_matching/pattern_sequence.h>
#include <pattern_matching/expression_builder.h>

#include <stdlib.h>

#include <utils/printing.h>


void parse_pattern_vardec(tokenizer_t* tkzr, context_t* c, pattern_variable_t* result, expression_t* resolution);
void parse_pattern_parameter(tokenizer_t* tkzr, context_t* c, pattern_variable_t* result);
void parse_pattern_type(tokenizer_t* tkzr, context_t* c, pattern_type_t* result, type_identifier_t* resolution);
void parse_pattern_type_body(tokenizer_t* tkzr, context_t* c, pattern_type_t* result, type_identifier_t* resolution);


void parse_pattern_dimension_array(tokenizer_t* tkzr, context_t* c, pattern_dimension_array_t* result, dimension_array_t* resolution){
  *result = (pattern_dimension_array_t){.dimension_count = 0, .dimensions = NULL};

  token_t* t = current_token(tkzr);
  while(t->type != TK_NONE){
    //dimensions may be defined with an expression or declared as a pattern variable
    if(t->type == TK_VECTOR && t->is_open){
      t = next_token(tkzr);
      pattern_value_t* dimension = add_pattern_dimension(result);
      expression_t* resolved_dmsn = add_dimension(resolution);
      if(detect_var_declaration(tkzr)){
        dimension->is_param = true;
        parse_pattern_vardec(tkzr, c, &dimension->param, resolved_dmsn);
        t = next_token(tkzr);
      }
      else{
        dimension->is_param = false;
        type_identifier_t return_type;
        parse_expression(tkzr, c, &dimension->base_value, &return_type);
        copy_expression(resolved_dmsn, &dimension->base_value);
        //TODO: check type
        destroy_type_identifier(&return_type);
      }
      
      t = next_token(tkzr);
    }
    //the dimension might also just be a single number
    else if(t->type == TK_NUMERIC){
      pattern_value_t* dimension = add_pattern_dimension(result);
      dimension->is_param = false;
      init_expression_literal_token(&dimension->base_value, t);
    }
    else if(!is_asterisk(t)){
      break;
    }
    t = next_token(tkzr);
  }
}

void construct_pattern_sequence(tokenizer_t* tkzr, context_t* c, p_sequence_t* result, token_type_t end_type){
  p_sequence_init(result);
  token_t* t = current_token(tkzr);

  while(t->type != TK_ENDLINE && t->type != TK_NONE){
    if(t->type == end_type && !((end_type == TK_VECTOR || end_type == TK_TYPE) && t->is_open)){
      break;
    }
    p_sequence_entry_t* next = p_push_entry(result);
    if(t->type == TK_VECTOR && t->is_open){
      next_token(tkzr);
      if(detect_var_declaration(tkzr)){
        init_p_sequence_parameter_entry(next);
        pattern_variable_t var;
        parse_pattern_parameter(tkzr, c, &var);
        
        *next->var_type = var.type;
        next->const_lvl = var.constant_lvl;
      }
      else{
        init_p_sequence_expression_entry(next);
        
        parse_expression(tkzr, c, next->base_value, next->return_type);
      }
    }
    else if(t->type == TK_TYPE && t->is_open){
      init_p_sequence_type_identifier_entry(next);
      next->type_id->dimensions = (pattern_dimension_array_t){.dimensions = NULL, .dimension_count = 0};
      parse_pattern_type_body(tkzr, c, next->type_id, next->resolution);
    }
    else if(t->type == TK_NUMERIC || t->type == TK_STRING || t->type == TK_CHAR){
      init_p_sequence_expression_entry(next);
      init_expression_literal_token(next->base_value, t);
      init_type_identifier_raw_bits(next->return_type, 8);
    }
    else if(t->type == TK_IDENTIFIER){
      init_p_sequence_identifier_entry(next);
      next->identifier = symbol_table_add(&c->symbols, t->content);
    }
    else{
      error(c, t, E_expr_badtoken);
    }

    t = next_token(tkzr);
  }
}

void parse_pattern_type_body(tokenizer_t* tkzr, context_t* c, pattern_type_t* result, type_identifier_t* resolution){
  token_t* t = current_token(tkzr);
  if(!(t->type == TK_TYPE && t->is_open)){
    //Throw error, expected '['
    error(c, t, E_pattern_type_no_start);
    return;
  }
  result->type = TYPE_ID_CALL;
  result->is_param = false;
  t = next_token(tkzr);
  p_sequence_t seq;
  construct_pattern_sequence(tkzr, c, &seq, TK_TYPE);
  build_pattern_type(&seq, &c->type_trie, result, resolution, c); 

  p_sequence_destroy(&seq);
}


void parse_pattern_type(tokenizer_t* tkzr, context_t* c, pattern_type_t* result, type_identifier_t* resolution){
  result->type = TYPE_ID_VECTOR;
  result->component_count = 0;
  result->components = NULL;
  parse_pattern_dimension_array(tkzr, c, &result->dimensions, &resolution->dimensions);
  parse_pattern_type_body(tkzr, c, result, resolution);
}

void parse_pattern_vardec(tokenizer_t* tkzr, context_t* c, pattern_variable_t* result, expression_t* resolution){
  token_t* t = current_token(tkzr);

  result->constant_lvl = 1;
  result->type = (pattern_type_t){.type = TYPE_ID_VECTOR, .component_count = 0, .components = NULL};
  if(t->type != TK_IDENTIFIER){
    error(c, t, E_vardec_noname);
    return;
  }
  int name = symbol_table_add(&c->symbols, t->content);


  t = next_token(tkzr);
  if(t->type != TK_DECL){
    error(c, t, E_vardec_nodecl);
  }else{
    result->constant_lvl = t->decl_const_lvl;
  }
  
  next_token(tkzr);

  variable_declaration_t vardec = {
    .constant_lvl = result->constant_lvl, 
    .var_name = name};
  
  parse_pattern_type(tkzr, c, &result->type, &vardec.type);

  init_expression_var_read(resolution, c->fn_trie.match_count);
  pattern_trie_push_variable(&c->fn_trie, &vardec);
  
  return;
}

void parse_pattern_parameter(tokenizer_t* tkzr, context_t* c, pattern_variable_t* result){
  if(!detect_var_declaration(tkzr)){
    *result = (pattern_variable_t){
      .constant_lvl = CL_CONST, 
      .type = {
        .type = TYPE_ID_VECTOR,
        .component_count = 0,
        .components = NULL
      }};
    return;
  }
  expression_t resolution;
  parse_pattern_vardec(tkzr, c, result, &resolution);
  destroy_expression(&resolution);


  token_t* t = next_token(tkzr);
  if(t->type == TK_FORCE_EXP_END){
    t = next_token(tkzr);
  }
  if(t->type == TK_VECTOR && !t->is_open){
    return;
  }

  pattern_variable_t var = *result;
  *result = (pattern_variable_t){
    .constant_lvl = CL_MUTABLE, 
    .type = {
      .type = TYPE_ID_VECTOR, 
      .component_count = 1,
      .components = malloc(sizeof(pattern_value_t))}};
  
  pattern_type_t* rtype = &result->type;
  rtype->components[0] = var.type;
  
  while(detect_var_declaration(tkzr)){
    rtype->components = realloc(rtype->components, ++rtype->component_count * sizeof(pattern_value_t));
    expression_t resolution;
    pattern_variable_t var;
    parse_pattern_vardec(tkzr, c, &var, &resolution);
    rtype->components[rtype->component_count - 1] = var.type;

    destroy_expression(&resolution);

    t = next_token(tkzr);
    if(t->type == TK_FORCE_EXP_END){
      t = next_token(tkzr);
    }

    if(t->type == TK_VECTOR && !t->is_open){
      break;
    }
  }
}

void parse_pattern(tokenizer_t* tkzr, context_t* c, token_type_t end_type, pattern_t* result){
  token_t* t = current_token(tkzr);
  *result = (pattern_t){.entries = NULL, .entry_count = 0, .exp_count = 0, .type_count = 0};
  while(t->type != TK_NONE){
    if(t->type == TK_IDENTIFIER){
      //Takes ownership of token content
      pattern_entry_t* new_entry = add_pattern_entry(result);

      *new_entry = (pattern_entry_t){.type = PATTERN_IDENTIFIER, .identifier = symbol_table_add(&c->symbols, t->content)};
    }
    else if(t->type == TK_VECTOR && t->is_open){
      pattern_entry_t* new_entry = add_pattern_entry(result);
      t = next_token(tkzr);
      new_entry->type = PATTERN_VARIABLE;
      parse_pattern_parameter(tkzr, c, &new_entry->variable);
      result->exp_count++;
    }
    else if(t->type == TK_TYPE && t->is_open){
      pattern_entry_t* new_entry = add_pattern_entry(result);
      new_entry->type = PATTERN_TYPE;
      type_identifier_t resolution;
      t = next_token(tkzr);
      parse_pattern_type(tkzr, c, &new_entry->pattern_type, &resolution);

      //TODO: do we need to do something with the resolved type?
      destroy_type_identifier(&resolution);
      result->type_count++;
      printf("type entry\n");
    }
    else if(t->type == end_type){
      if(result->entry_count == 0){
        error(c, t, E_pattern_empty);
      }
      return;
    }
    else{
      error(c, t, E_pattern_badtoken);
    }
    t = next_token(tkzr);
  }
}