#pragma once
#include <stdint.h>
#include <stddef.h>

typedef uint64_t hash_t;

void hash_init(hash_t* hash);
void hash_push_int(hash_t* hash, uint64_t data);
void hash_push_data(hash_t* hash, const void* data, size_t bytes);
void hash_push_string(hash_t* hash, const char* str);

hash_t hash_string(const char* input);
hash_t hash_int(int input);