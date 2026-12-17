#include <parser/declarations.h>

#include <parser/expression.h>
#include <parser/pattern.h>
#include <parser/parser.h>
#include <dimension-IR/ir_parser.h>
#include <tokens/tokenizer.h>


#include <stdbool.h>
#include <stdio.h>
#include <utils/printing.h>
#include <utils/addition.h>
#include <utils/destruction.h>


bool detect_var_declaration(tokenizer_t* tkzr){
  return current_token(tkzr)->type == TK_IDENTIFIER && lookahead_token(tkzr, 1)->type == TK_DECL;
}

bool detect_type_declaration(tokenizer_t* tkzr){
  token_t* t = current_token(tkzr);
  return t->type == TK_KEYWORD && t->keyword_id == 0;
}

bool detect_fn_declaration(tokenizer_t* tkzr){
  token_t* t = current_token(tkzr);
  return t->type == TK_KEYWORD && t->keyword_id == 4;
}

void parse_var_declaration(tokenizer_t* tkzr, context_t* c){
  variable_declaration_t var;
  token_t* t = current_token(tkzr);
  if(t->type != TK_IDENTIFIER){
    error(c, t, E_vardec_noname);
  }
  else{
    var.var_name = symbol_table_add(&c->symbols, t->content);
  }
    
  t = next_token(tkzr);

  if(t->type != TK_DECL){
    error(c, t, E_vardec_nodecl);
  }
  else{
    var.constant_lvl = t->decl_const_lvl;
  }
  t = next_token(tkzr);
  parse_type_identifier(tkzr, c, &var.type);

  pattern_trie_push_variable(&c->fn_trie, &var);
}

void parse_type_entry(tokenizer_t* tkzr, context_t* c, type_entry_t* result);

void parse_type_of_type_entry(tokenizer_t* tkzr, context_t* c, type_entry_t* result){
  
  token_t* t = current_token(tkzr);
  result->is_vector = true;
  result->subvector.is_enum = false;
  result->subvector.component_count = 0;
  result->subvector.components = NULL;
  if(t->type == TK_KEYWORD && t->keyword_id == 3){
    result->subvector.is_enum = true;
    t = next_token(tkzr);
  }
  if(detect_type_identifier(tkzr)){
    result->is_vector = false;
    parse_type_identifier(tkzr, c, &result->base);
    return;
  }

  if(t->type != TK_VECTOR || !t->is_open){
    error(c, t, E_typedec_novalue);
    return;
  }
  t = next_token(tkzr);

  while(t->type != TK_NONE){
    if(t->type == TK_VECTOR && !t->is_open){
      return;
    }
    if(t->type == TK_FORCE_EXP_END){
      t = next_token(tkzr);
      continue;
    }

    if(detect_var_declaration(tkzr)){
      parse_type_entry(tkzr, c, add_vector_component(result));
    }
    else if(result->subvector.is_enum && t->type == TK_IDENTIFIER){
      type_entry_t* new = add_vector_component(result);
      new->is_vector = true;
      new->name = symbol_table_add(&c->symbols, t->content);
      new->const_lvl = CL_SUPERCONST;
      new->subvector.component_count = 0;
      new->subvector.components = NULL;
    }
    else{
      type_entry_t* new = add_vector_component(result);
      new->name = 0;
      new->const_lvl = CL_MUTABLE;
      parse_type_of_type_entry(tkzr, c, new);
    }
    t = next_token(tkzr);
  }
  error(c, t, E_typedec_eof);
}

void parse_type_entry(tokenizer_t* tkzr, context_t* c, type_entry_t* result){
  token_t* t = current_token(tkzr);

 
  if(t->type != TK_IDENTIFIER){
    error(c, t, E_typedec_entry_noname);
  }
  result->name = symbol_table_add(&c->symbols, t->content);
  t = next_token(tkzr);

  if(t->type != TK_DECL){
    error(c, t, E_typedec_entry_nodecl);
  }
  result->const_lvl = t->decl_const_lvl;
  t = next_token(tkzr);
  
  parse_type_of_type_entry(tkzr, c, result);
}

void parse_type_declaration(tokenizer_t* tkzr, context_t* c){
  type_declaration_t dec;

  if(!detect_type_declaration(tkzr)){
    return;
  }
  context_scope_in(c);
  token_t* t = next_token(tkzr);

  if(t->type != TK_TYPE || !t->is_open){
    error(c, t, E_typedec_nolabel);
    return;
  }
  t = next_token(tkzr);
  parse_pattern(tkzr, c, TK_TYPE, &dec.match_pattern);

  t = next_token(tkzr);

  if(t->type != TK_KEYWORD || !(t->keyword_id == 1 || t->keyword_id == 2)){
    print_token_with_info(t);
    printf("\n");
    error(c, t, E_typedec_nois);
    // destroy_pattern(&dec.match_pattern);
    // next_newline(tkzr);
    // return;
  }
  dec.is_is = (t->keyword_id == 1);
  
  t = next_token(tkzr);
  parse_type_of_type_entry(tkzr, c, &dec.entry);

  context_scope_out(c);

  pattern_trie_push_type(&c->type_trie, &dec);

  next_newline(tkzr);
}

void parse_fn_declaration(tokenizer_t* tkzr, context_t* c){
  if(!detect_fn_declaration(tkzr)){
    return;
  }
  
  function_definition_t dec;
  token_t* t = next_token(tkzr);
 
  context_scope_in(c);


  parse_pattern(tkzr, c, TK_KEYWORD, &dec.match);
  register_file_t registers;
  register_file_init(&registers);
  for(int i = pattern_trie_current_scope(&c->fn_trie); i < c->fn_trie.match_count; i++){
    if(c->fn_trie.matches[i].type == MATCH_VARIABLE){
      //register_file_push_named(&registers, c->fn_trie.matches[i].vardec.var_name);
    }
  }
  t = current_token(tkzr);
  
  dec.is_IR = false;
  dec.priority = 0;
  bool has_makes = false, has_priority = false, has_does = false;
  while(t->type != TK_ENDLINE){
    if(t->type != TK_KEYWORD){
      error(c, t, E_fndec_nokwd);
      break;
    }
    if(t->keyword_id == 5){
      //makes clause
      if(has_makes){
        error(c, t, E_fndec_twomakes);
        break;
      }
      has_makes = true;
      t = next_token(tkzr);

      if(detect_type_identifier(tkzr)){
        parse_type_identifier(tkzr, c, &dec.return_type);
      }
      else if(!has_does){
        has_does = true;
        expression_t* line = add_line(&dec.body);
        parse_one_line_function_body(tkzr, c, line, &dec.return_type);
      }
      else{
        error(c, t, E_fndec_notype); //TODO: MORE SPECIFIC!!
        break;
      }
    }
    else if(t->keyword_id == 7){
      //priority clause
      if(has_priority){
        error(c, t, E_fndec_twopriority);
        break;
      }
      has_priority = true;

      t = next_token(tkzr);
      type_identifier_t return_type;
      expression_t priority;
      parse_expression(tkzr, c, &priority, &return_type);

      //TODO: set priority for real
      dec.priority = 0;
      //TODO: validate type
      destroy_type_identifier(&return_type);
      destroy_expression(&priority);
    }
    else if(t->keyword_id == 6){
      //does clause
      if(has_does){
        error(c, t, E_fndec_twodoes);
        break;
      }
      has_does = true;
      t = next_token(tkzr);

      dec.is_IR = false;
      dec.body = (block_t){.line_count = 0, .lines = NULL};

      if(t->type != TK_BLOCK || !t->is_open){
        expression_t* line = add_line(&dec.body);
        parse_one_line_function_body(tkzr, c, line, &dec.return_type);
        continue;
      }

      t = next_token(tkzr);
      if(t->type == TK_IR){
        dec.is_IR = true;
        t = next_token(tkzr);
        parse_ir(tkzr, c, &dec.ir, registers);
        t = next_token(tkzr);
        print_token_with_info(t);
      }
      else{
        parse_block(tkzr, c, &dec.body);
      }
      
    }
    else{
      error(c, t, E_fndec_nokwd);
      break;
    }
    t = next_token(tkzr);
  }

  context_scope_out(c);
  destroy_register_file(&registers);
  if(!has_does){
    destroy_function_definition(&dec);
    
  }
  else{
    pattern_trie_push_function(&c->fn_trie, &dec);
  }

  next_newline(tkzr);
}