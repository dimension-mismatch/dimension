#pragma once
#include <constructs.h>

typedef struct variable_lookup{
  int* match_ids;
  int active_var_id;
  int active_field_count;
  int count;
  bool is_active_var;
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

void variable_table_init(variable_table_t* vt);

void variable_table_destroy(variable_table_t* vt);

void variable_table_add_vardec(variable_table_t* vt, variable_declaration_t vardec);

void variable_table_add_field(variable_table_t* vt, int field_name);

void variable_table_scope_in(variable_table_t* vt);

void variable_table_scope_out(variable_table_t* vt);

int variable_table_current_scope(variable_table_t* vt);

variable_lookup_t* variable_table_lookup(variable_table_t* vt, int name);

variable_declaration_t* variable_table_lookup_variable(variable_table_t*vt, int name);

bool variable_table_lookup_field(variable_table_t* vt, int name);