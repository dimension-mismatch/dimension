#include <hash_table/symbol_table.h>

#include <hash_table/fnv_hash.h>

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <colors.h>

#define FILL_FACTOR 0.65

#define TOMBSTONE 1

bool ste_is_occupied(symbol_table_entry_t entry){
  return entry.hash != 0;
}

bool ste_has_value(symbol_table_entry_t entry){
  return !(entry.hash == 0 || entry.hash == TOMBSTONE);
}

int ste_inc_index(int i, int length){
  return (++i == length)? 0 : i;
}

int ste_dec_index(int i, int length){
  return ((i == 0)? length : i) - 1;
}


void symbol_table_init(symbol_table_t* table){
  *table = (symbol_table_t){};
}

void symbol_table_destroy(symbol_table_t* table){
  for(int i = 0; i < table->array_size; i++){
    symbol_table_entry_t entry = table->array[i];
    if(ste_has_value(entry)){
      free(entry.key);
    }
  }
  free(table->array);
  free(table->pop_index);
  free(table->scopes);
  *table = (symbol_table_t){};
}

char* symbol_table_lookup(symbol_table_t* table, int symbol){
  return table->array[table->pop_index[symbol]].key;
}

int* symbol_table_get(symbol_table_t* table, char* symbol){
  if(table->array_size == 0) return NULL;
  hash_t hash = hash_string(symbol);
  int i = hash % table->array_size;
  symbol_table_entry_t entry;
  while(ste_is_occupied(entry = table->array[i])){
    if(hash == entry.hash && !strcmp(symbol, entry.key)){
      return &(table->array[i].value);
    }
    i = ste_inc_index(i, table->array_size);
  }
  return NULL;
}

int insert_hash_symbol(symbol_table_entry_t* array, int length, symbol_table_entry_t entry){
  int i = entry.hash % length;
  while(ste_is_occupied(array[i])){
    if(entry.hash == array[i].hash && !strcmp(entry.key, array[i].key)){
      return i;
    }
    i = ste_inc_index(i, length);
  }
  array[i] = entry;
  return i;
}

void rehash_symbol_table(symbol_table_t* table, int size){
  symbol_table_entry_t* new_array = calloc(size, sizeof(symbol_table_entry_t));
  for(int i = 0; i < table->array_size; i++){
    symbol_table_entry_t entry = table->array[i];
    if(ste_has_value(entry)){
      table->pop_index[entry.value] = insert_hash_symbol(new_array, size, entry);
    }
  }
  free(table->array);
  table->array = new_array;
  table->array_size = size;
}

int st_insert_and_resize(symbol_table_t* table, char* symbol){
  int c = ++table->key_count;
  if(table->array_size == 0){
    rehash_symbol_table(table, 8);
  }
  else if(c > table->array_size * FILL_FACTOR){
    rehash_symbol_table(table, 2 * table->array_size);
  }
  symbol_table_entry_t entry = {.hash = hash_string(symbol), .key = strdup(symbol), .value = c - 1};
  return insert_hash_symbol(table->array, table->array_size, entry);
}

int symbol_table_add(symbol_table_t* table, char* symbol){
  int* already = symbol_table_get(table, symbol);
  if(already) return *already;

  
  int i = st_insert_and_resize(table, symbol);
  int c = table->key_count;

  table->pop_index = realloc(table->pop_index, c * sizeof(int));
  table->pop_index[c - 1] = i;
  return c - 1;
}


void print_symbol_table(symbol_table_t* table){
  for(int i = 0; i < table->key_count; i++){
    symbol_table_entry_t entry = table->array[table->pop_index[i]];
    printf("%i | ", i);
    printf("%s " BLUE "(%lx)" RESET_COLOR, entry.key, entry.hash);
    printf("\n");
  }
  printf("scopes: ");
  for(int i = 0; i < table->scope_depth; i++){
    printf("%i, ", table->scopes[i]);
  }
  printf("\n");
}

void symbol_table_scope_in(symbol_table_t* table){
  int d = ++table->scope_depth;
  table->scopes = realloc(table->scopes, d * sizeof(int));
  table->scopes[d - 1] = table->key_count;
}

void st_clear_entry(symbol_table_t* table, int index){
  symbol_table_entry_t* entry = table->array + index;
  int next = ste_inc_index(index, table->array_size);
  if(ste_is_occupied(table->array[next])){
    entry->hash = TOMBSTONE;
  }
  else{
    entry->hash = 0;
    int j = ste_dec_index(index, table->array_size);
    while(table->array[j].hash == TOMBSTONE){
      table->array[j].hash = 0;
      j = ste_dec_index(j, table->array_size);
    }
  }
  
  entry->value = 0;
  entry->key = 0;
}

void symbol_table_scope_out(symbol_table_t* table){
  int d = --table->scope_depth;
  int kc = table->scopes[d];
  table->scopes = realloc(table->scopes, d * sizeof(int));
  for(int i = table->key_count - 1; i >= kc; i--){
    int j = table->pop_index[i];
    free(table->array[j].key);
    st_clear_entry(table, j);
  }
  table->pop_index = realloc(table->pop_index, kc * sizeof(int));
  table->key_count = kc;
}