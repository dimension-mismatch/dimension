#include <context.h>
#include <constructs.h>
#include <pattern_matching/pattern_trie.h>
#include <error_handling/error_manager.h>
#include <utils/printing.h>
#include <builtins.h>

#include <colors.h>



void context_init(context_t* context, error_manager_t* errors){
  pattern_trie_init(&context->fn_trie);
  pattern_trie_init(&context->type_trie);
  variable_table_init(&context->var_table);
  symbol_table_init(&context->symbols);
  symbol_table_add(&context->symbols, "");
  load_builtins(context);
  context->errors = errors;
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
  throw_error(context->errors, error_id, t->pos);
}


void context_destroy(context_t* c){
  destroy_pattern_trie(&c->fn_trie);
  destroy_pattern_trie(&c->type_trie);
  variable_table_destroy(&c->var_table);
  symbol_table_destroy(&c->symbols);
}

void print_context(context_t* c){
  printf(MAGENTA BOLD "\nType Trie:\n" RESET_COLOR);
  print_pattern_trie(&c->type_trie, c);
  printf(MAGENTA BOLD "\nFunction Trie:\n" RESET_COLOR);
  print_pattern_trie(&c->fn_trie, c);
  printf("\n");
  printf(MAGENTA BOLD "\nVariables:\n" RESET_COLOR);
  print_variable_table(&c->var_table, c);
  printf(MAGENTA BOLD "\nActive Symbols:\n" RESET_COLOR);
  print_symbol_table(&c->symbols);
}

void context_push_type_entry(context_t* c, type_entry_t* entry){
  if(entry->name != 0) variable_table_add_field(&c->var_table, entry->name);
  if(entry->is_vector){
    for(int i = 0; i < entry->subvector.component_count; i++){
      context_push_type_entry(c, entry->subvector.components + i);
    }
  }

}

void context_push_type(context_t* c, type_declaration_t* type){
  pattern_trie_push_type(&c->type_trie, type);
  context_push_type_entry(c, &type->entry);
}

type_declaration_t* type_lookup(context_t* context, int type_id){
  if(type_id >= context->type_trie.match_count) return NULL;
  trie_match_result_t* match = context->type_trie.matches + type_id;
  return &match->typedec;
}

variable_declaration_t* variable_lookup(context_t* context, int var_id){
  if(var_id >= context->var_table.match_count) return NULL;
  variable_match_t* match = context->var_table.matches + var_id;
  if(match->is_field) return NULL;
  return match->vardec;
}

function_definition_t* function_lookup(context_t* context, int fn_id){
  if(fn_id >= context->fn_trie.match_count) return NULL;
  trie_match_result_t* match = context->fn_trie.matches + fn_id;
  return &match->fndec;
}