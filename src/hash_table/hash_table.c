#include <hash_table/hash_table.h>
#include <colors.h>

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <stdbool.h>

#define FILL_FACTOR 0.65

#define TOMBSTONE 1

bool is_occupied(struct hash_entry entry){
  return entry.hash != 0;
}

bool has_value(struct hash_entry entry){
  return !(entry.hash == 0 || entry.hash == TOMBSTONE);
}

int inc_index(int i, int length){
  return (++i == length)? 0 : i;
}

int dec_index(int i, int length){
  return ((i == 0)? length : i) - 1;
}

hash_t clean_hash(hash_t hash){
  return hash < 2 ? 2 : hash;
}

void init_hash_table(hash_table_t* table){
  table->array = NULL;
  table->array_size = 0;
  table->key_count = 0;
}


void destroy_hash_table(hash_table_t *table){
  for(int i = 0; i < table->array_size; i++){
    struct hash_entry entry = table->array[i];
    if(has_value(entry)){
      free(entry.key);
    }
  }
  free(table->array);
  table->array = NULL;
  table->key_count = 0;
}




void insert_hash_entry(struct hash_entry* array, int length, struct hash_entry entry){
  int i = entry.hash % length;
  while(is_occupied(array[i])){
    if(entry.hash == array[i].hash && !strcmp(entry.key, array[i].key)){
      return;
    }
    i = inc_index(i, length);
  }
  array[i] = entry;
}

void rehash_table(hash_table_t* table, int size){
  struct hash_entry* new_array = calloc(size, sizeof(struct hash_entry));
  for(int i = 0; i < table->array_size; i++){
    struct hash_entry entry = table->array[i];
    if(has_value(entry)){
      insert_hash_entry(new_array, size, entry);
    }
  }
  free(table->array);
  table->array = new_array;
  table->array_size = size;
}

void insert_entry_and_resize(hash_table_t* table, struct hash_entry entry){
  table->key_count++;
  if(table->array_size == 0){
    rehash_table(table, 8);
  }
  else if(table->key_count > table->array_size * FILL_FACTOR){
    rehash_table(table, 2 * table->array_size);
  }
  insert_hash_entry(table->array, table->array_size, entry);
}

void hash_key_value(hash_table_t* table, const char* key, uint64_t value){
  struct hash_entry new_entry = {.hash = clean_hash(hash_string(key)), .key = strdup(key), .value = value};
  insert_entry_and_resize(table, new_entry);
}

void clear_entry(hash_table_t* table, int index){
  struct hash_entry* entry = table->array + index;
  int next = inc_index(index, table->array_size);
  if(is_occupied(table->array[next])){
    entry->hash = TOMBSTONE;
  }
  else{
    entry->hash = 0;
    int j = dec_index(index, table->array_size);
    while(table->array[j].hash == TOMBSTONE){
      table->array[j].hash = 0;
      j = dec_index(j, table->array_size);
    }
  }
  
  entry->value = 0;
  entry->key = 0;
}

void remove_key_value(hash_table_t *table, const char *key){
  hash_t hash = clean_hash(hash_string(key));
  int i = hash % table->array_size;
  struct hash_entry entry;

  while(is_occupied(entry = table->array[i])){
    if(hash == entry.hash && !strcmp(key, entry.key)){
      free(entry.key);
      clear_entry(table, i);
      break;
    }
    i = inc_index(i, table->array_size);
  }
}



uint64_t* get_value_from_key(hash_table_t* table, const char* key){
  if(table->array_size == 0) return NULL;
  hash_t hash = clean_hash(hash_string(key));
  int i = hash % table->array_size;
  struct hash_entry entry;
  while(is_occupied(entry = table->array[i])){
    if(hash == entry.hash && !strcmp(key, entry.key)){
      return &(table->array[i].value);
    }
    i = inc_index(i, table->array_size);
  }
  return NULL;
}

void print_hash_table(hash_table_t* table){
  for(int i = 0; i < table->array_size; i++){
    struct hash_entry entry = table->array[i];
    printf("%i | ", i);
    if(is_occupied(entry)){
      if(has_value(entry)){
        printf("%s (%lx) -> %lu", entry.key, entry.hash, entry.value);
      }
      else{
        printf(BLACK "[tombstone]" RESET_COLOR);
      }
    }
    else{
      printf(BLACK "[empty]" RESET_COLOR);
    }
    printf("\n");
  }
}

void init_hash_table_from_array(hash_table_t* table, const char* const array[], int length){
  table->array_size = length / FILL_FACTOR;
  table->array = calloc(table->array_size, sizeof(struct hash_entry));
  for(int i = 0; i < length; i++){
    hash_key_value(table, array[i], i);
  }
}

void destroy_int_hash_table(int_hash_table_t *table){
  free(table->array);
  table->array = NULL;
  table->key_count = 0;
}

void hash_int_value(int_hash_table_t *table, uint64_t key, uint64_t value){
  struct hash_entry new_entry = {.hash = clean_hash(hash_int(key)), .int_key = key, .value = value};
  insert_entry_and_resize(table, new_entry);
}

void remove_int_value(int_hash_table_t *table, uint64_t key){
  if(table->array_size == 0) return;
  hash_t hash = clean_hash(hash_int(key));
  int i = hash % table->array_size;
  struct hash_entry entry;

  while(is_occupied(entry = table->array[i])){
    if(key == entry.int_key){
      clear_entry(table, i);
      break;
    }
    i = inc_index(i, table->array_size);
  }
}

uint64_t *get_value_from_int(int_hash_table_t *table, uint64_t key){
  if(table->array_size == 0) return NULL;
  hash_t hash = clean_hash(hash_int(key));
  int i = hash % table->array_size;
  struct hash_entry entry;
  while(is_occupied(entry = table->array[i])){
    if(key == entry.int_key){
      return &(table->array[i].value);
    }
    i = inc_index(i, table->array_size);
  }
  return NULL;
}

void hash_hash_value(int_hash_table_t* table, hash_t hash, uint64_t value){
  struct hash_entry new_entry = {.hash = clean_hash(hash), .int_key = 0, .value = value};
  insert_entry_and_resize(table, new_entry);
}

void remove_hash_value(int_hash_table_t* table, hash_t hash){
  if(table->array_size == 0) return;
  hash_t h = clean_hash(hash);
  int i = h % table->array_size;
  struct hash_entry entry;

  while(is_occupied(entry = table->array[i])){
    if(h == entry.hash){
      clear_entry(table, i);
      break;
    }
    i = inc_index(i, table->array_size);
  }
}

uint64_t* get_value_from_hash(int_hash_table_t* table, hash_t hash){
  if(table->array_size == 0) return NULL;
  hash_t h = clean_hash(hash);
  int i = h % table->array_size;
  struct hash_entry entry;
  while(is_occupied(entry = table->array[i])){
    if(h == entry.hash){
      return &(table->array[i].value);
    }
    i = inc_index(i, table->array_size);
  }
  return NULL;
}