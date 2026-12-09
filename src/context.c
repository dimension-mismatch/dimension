#include <context.h>
#include <constructs.h>
#include <hash_table/pattern_trie.h>
#include <error_handling/error_manager.h>
#include <utils/printing.h>
#include <memory/string_arena.h>

#include <colors.h>



void context_init(context_t* context){
  pattern_trie_init(&context->fn_trie);
  pattern_trie_init(&context->type_trie);
  string_arena_init(&context->strings);
}

void context_scope_in(context_t* context){
  pattern_trie_scope_in(&context->fn_trie);
  pattern_trie_scope_in(&context->type_trie);
  string_arena_scope_in(&context->strings);
}

void context_scope_out(context_t* context){
  pattern_trie_scope_out(&context->fn_trie);
  pattern_trie_scope_out(&context->type_trie);
  string_arena_scope_out(&context->strings);
}


void tc_throw_error(context_t* tc, int error_num){
  //throw_error(&tc->error_manager, error_num, tc->index);
}



void context_destroy(context_t* c){
  destroy_pattern_trie(&c->fn_trie);
  destroy_pattern_trie(&c->type_trie);
  string_arena_destroy(&c->strings);
  //destroy_error_manager(&tc->error_manager);
}

void print_context(context_t* c){
  printf(MAGENTA BOLD "\nType Trie:\n" RESET_COLOR);
  print_pattern_trie(&c->type_trie, c);
  printf(MAGENTA BOLD "\nFunction Trie:\n" RESET_COLOR);
  print_pattern_trie(&c->fn_trie, c);
  printf("\n");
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