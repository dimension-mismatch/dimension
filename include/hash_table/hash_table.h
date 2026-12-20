#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <hash_table/fnv_hash.h>

struct hash_entry{
  hash_t hash;
  uint64_t value;
  union{
    char* key;
    uint64_t int_key;
  };
};



typedef struct{
  int array_size;
  int key_count;
  struct hash_entry* array;
} hash_table_t;

typedef hash_table_t int_hash_table_t;




void init_hash_table(hash_table_t* table);

void init_hash_table_from_array(hash_table_t* table, const char* const array[], int length);

void hash_key_value(hash_table_t *table, const char *key, uint64_t value);

void remove_key_value(hash_table_t *table, const char* key);



uint64_t *get_value_from_key(hash_table_t *table, const char *key);




void destroy_hash_table(hash_table_t *table);



void print_hash_table(hash_table_t *table);



void destroy_int_hash_table(int_hash_table_t* table);

void hash_int_value(int_hash_table_t *table, uint64_t key, uint64_t value);

void remove_int_value(int_hash_table_t *table, uint64_t key);

uint64_t *get_value_from_int(int_hash_table_t *table, uint64_t key);


void hash_hash_value(int_hash_table_t* table, hash_t hash, uint64_t value);

void remove_hash_value(int_hash_table_t* table, hash_t hash);

uint64_t* get_value_from_hash(int_hash_table_t* table, hash_t hash);