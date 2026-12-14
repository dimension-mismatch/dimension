#include <context.h>
#include <constructs.h>
#include <pattern_matching/pattern_trie.h>
#include <error_handling/error_manager.h>
#include <utils/printing.h>

#include <colors.h>



void context_init(context_t* context){
  pattern_trie_init(&context->fn_trie);
  pattern_trie_init(&context->type_trie);
  symbol_table_init(&context->symbols);
  error_manager_init(&context->errors);
  symbol_table_add(&context->symbols, "");
}

void context_scope_in(context_t* context){
  pattern_trie_scope_in(&context->fn_trie);
  pattern_trie_scope_in(&context->type_trie);
}

void context_scope_out(context_t* context){
  pattern_trie_scope_out(&context->fn_trie);
  pattern_trie_scope_out(&context->type_trie);
}



void error(context_t* context, token_t* t, int error_id){
  printf("error thrown at line: %i, col: %i", t->pos.line, t->pos.col);
  throw_error(&context->errors, error_id, t->pos);
}

void context_error_printout(context_t* context, tokenizer_t* tkzr){
  error_printout(&context->errors, tkzr);
}

void context_destroy(context_t* c){
  destroy_pattern_trie(&c->fn_trie);
  destroy_pattern_trie(&c->type_trie);
  symbol_table_destroy(&c->symbols);
  destroy_error_manager(&c->errors);
}

void print_context(context_t* c){
  printf(MAGENTA BOLD "\nType Trie:\n" RESET_COLOR);
  print_pattern_trie(&c->type_trie, c);
  printf(MAGENTA BOLD "\nFunction Trie:\n" RESET_COLOR);
  print_pattern_trie(&c->fn_trie, c);
  printf("\n");

  printf(MAGENTA BOLD "\nActive Symbols:\n" RESET_COLOR);
  print_symbol_table(&c->symbols);
}

type_declaration_t* type_lookup(context_t* context, int type_id){
  trie_match_result_t* match = context->type_trie.matches + type_id;
  return &match->typedec;
}

variable_declaration_t* variable_lookup(context_t* context, int var_id){
  trie_match_result_t* match = context->fn_trie.matches + var_id;
  return &match->vardec;
}

function_definition_t* function_lookup(context_t* context, int fn_id){
  trie_match_result_t* match = context->fn_trie.matches + fn_id;
  return &match->fndec;
}