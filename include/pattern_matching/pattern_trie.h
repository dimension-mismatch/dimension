#pragma once
#define NO_MATCH -1
#include <hash_table/hash_table.h>

#include <constructs.h>


typedef enum{
  MATCH_TYPE,
  MATCH_FUNCTION,
  MATCH_VARIABLE
}trie_match_type_t;




typedef struct type_lookup{
  int count;
  int* match_ids;
}type_lookup_t;


typedef struct pattern_trie_node{
  pattern_entry_t pattern;
  int_hash_table_t next_parameters;
  int_hash_table_t next_identifiers;
  int_hash_table_t next_pattern_types;
  int children_count;
  struct pattern_trie_node** children;
  struct pattern_trie_node* parent;
  int match_index;
  
  int max_child_priority;

  int lookup_count;
  type_lookup_t* lookups;
}pattern_trie_node_t;

typedef struct{
  trie_match_type_t type;
  struct pattern_trie_node* match;
  int index;
  int priority;
  int length;
  union{
    variable_declaration_t vardec;
    type_declaration_t typedec;
    function_definition_t fndec;
  };
}trie_match_result_t;

typedef struct{
  pattern_trie_node_t* root;
  int match_count;
  trie_match_result_t* matches;
  int scope_levels;
  int* scopes;
}pattern_trie_t;


trie_match_result_t* pattern_trie_validate_pattern(pattern_trie_t* trie, pattern_t* pattern);

void pattern_trie_init(pattern_trie_t* trie);

void pattern_trie_push_type(pattern_trie_t* trie,  type_declaration_t* type);

void pattern_trie_push_function(pattern_trie_t* trie, function_definition_t* fn);

void pattern_trie_push_variable(pattern_trie_t* trie, variable_declaration_t* var);

void pattern_trie_push_field(pattern_trie_t* trie, int field_name);

pattern_trie_node_t* pattern_trie_node_match_identifier(pattern_trie_node_t* node, int identifier);

pattern_trie_node_t* pattern_trie_node_match_type_identifier(pattern_trie_node_t* node, type_identifier_t* typeid);

pattern_trie_node_t* pattern_trie_node_match_expression(pattern_trie_node_t* node, type_identifier_t* return_type, const_lvl_t const_lvl);

pattern_trie_node_t* pattern_trie_node_match_pattern_type(pattern_trie_node_t* node, pattern_type_t* ptype);

pattern_trie_node_t* pattern_trie_node_match_pattern_variable(pattern_trie_node_t* node, pattern_type_t* var_type);

pattern_trie_node_t* pattern_trie_node_match_pattern_value(pattern_trie_node_t* node, pattern_value_t* pval, pattern_type_t* return_type);

void destroy_pattern_trie(pattern_trie_t* trie);


void pattern_trie_scope_in(pattern_trie_t* trie);

void pattern_trie_scope_out(pattern_trie_t* trie);

int pattern_trie_current_scope(pattern_trie_t* trie);

