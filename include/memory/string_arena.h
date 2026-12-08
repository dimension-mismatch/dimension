#pragma once
#include <memory/arena_allocation.h>

typedef struct{
  arena_t* scopes;
  int scope_depth;
  int capacity;
}string_arena_t;

void string_arena_init(string_arena_t* arena);

char* string_arena_strdup(string_arena_t* arena, char* str);

char* string_arena_enclosing_scope_strdup(string_arena_t* arena, char* str);

void string_arena_scope_in(string_arena_t* arena);

void string_arena_scope_out(string_arena_t* arena);

void string_arena_destroy(string_arena_t* arena);