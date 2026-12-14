#pragma once

#include <pattern_matching/pattern_trie.h>
#include <constructs.h>
#include <error_handling/error_manager.h>
#include <hash_table/symbol_table.h>

typedef struct{
  pattern_trie_t fn_trie;
  pattern_trie_t type_trie;
  symbol_table_t symbols;
  error_manager_t errors;
}context_t;

void context_init(context_t* context);

void context_scope_in(context_t* context);

void context_scope_out(context_t* context);

void context_destroy(context_t* c);

void print_context(context_t* c);

void error(context_t* context, token_t* t, int error_id);

void context_error_printout(context_t* context, tokenizer_t* tkzr);

type_declaration_t* type_lookup(context_t* context, int type_id);

variable_declaration_t* variable_lookup(context_t* context, int var_id);

function_definition_t* function_lookup(context_t* context, int fn_id);


