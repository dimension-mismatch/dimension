#pragma once
#include <constructs.h>

typedef struct variable_lookup{
  int count;
  int* match_ids;
}variable_lookup_t;

typedef struct{
  bool is_field;
  union{
    variable_declaration_t* vardec;
    int name;
  };
}variable_match_t;

typedef struct variable_table{
  int_hash_table_t table;
  variable_lookup_t* lookups;
  int match_count;
  variable_match_t* matches;
  int scope_depth;
  int* scopes;
}variable_table_t;

void variable_table_init(variable_table_t* map);

void variable_table_destroy(variable_table_t* map);

void variable_table_add_vardec(variable_table_t* map, variable_declaration_t vardec);

void variable_table_add_field(variable_table_t* map, int field_name);

void variable_table_scope_in(variable_table_t* map);

void variable_table_scope_out(variable_table_t* map);

