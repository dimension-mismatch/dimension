#pragma once

#include <hash_table/hash_table.h>

typedef struct{
  hash_t hash;
  char* key;
  int value;
}symbol_table_entry_t;

typedef struct{
  int array_size;
  int key_count;
  symbol_table_entry_t* array;
  int* pop_index;
  int* scopes;
  int scope_depth;
}symbol_table_t;

void symbol_table_init(symbol_table_t* table);

void symbol_table_destroy(symbol_table_t* table);

int* symbol_table_lookup(symbol_table_t* table, char* symbol);

int symbol_table_add(symbol_table_t* table, char* symbol);

//int symbol_table_add_enclosing_scope(symbol_table_t* table, char* symbol);

void print_symbol_table(symbol_table_t* table);


void symbol_table_scope_in(symbol_table_t* table);

void symbol_table_scope_out(symbol_table_t* table);