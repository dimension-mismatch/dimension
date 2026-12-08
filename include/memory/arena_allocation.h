#pragma once
#include <stdint.h>
#include <stddef.h>

typedef struct{
    void* data;
    void* cursor;
    void* end;
} arena_t;

void arena_init(arena_t* arena, size_t byte_count);

void* arena_malloc(arena_t* arena, size_t byte_count);

char* arena_strdup(arena_t* arena, char* str);

void arena_clear(arena_t* arena);

void arena_destroy(arena_t* arena);

