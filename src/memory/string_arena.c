#include <memory/string_arena.h>
#include <stdio.h>
#include <stdlib.h>

void string_arena_init(string_arena_t* arena){
  arena->scopes = NULL;
  arena->scope_depth = 0;
  arena->capacity = 0;
}

arena_t* current_scope(string_arena_t* arena){
  return arena->scopes + arena->scope_depth - 1;
}

char* string_arena_strdup(string_arena_t* arena, char* str){
  return arena_strdup(current_scope(arena), str);
}

char* string_arena_enclosing_scope_strdup(string_arena_t* arena, char* str){
  return arena_strdup(current_scope(arena) - 1, str);
}

void string_arena_scope_in(string_arena_t* arena){
  int c = ++arena->scope_depth;
  if(c > arena->capacity){
    arena->capacity = (arena->capacity == 0) ? 1 : 2 * arena->capacity;
    arena->scopes = realloc(arena->scopes, arena->capacity * sizeof(arena_t));
    for(int i = c - 1; i < arena->capacity; i++){
      arena->scopes[i].data = NULL;
    }
  }
  
  if(arena->scopes[c - 1].data){
    arena_clear(arena->scopes + c - 1);
  }
  else{
    arena_init(arena->scopes + c - 1, 512);
  }
  
  
}

void string_arena_scope_out(string_arena_t* arena){
  --arena->scope_depth;
}

void string_arena_destroy(string_arena_t* arena){
  for(int i = 0; i < arena->capacity; i++){
    arena_destroy(arena->scopes + i);
  }
  
  free(arena->scopes);
  arena->scopes = NULL;
  arena->scope_depth = 0;
}