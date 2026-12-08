#include <memory/arena_allocation.h>

#include <stdlib.h>
#include <stdio.h>


void arena_init(arena_t* arena, size_t byte_count){
    void* data = malloc(byte_count);
    if(!data){
        printf("Failed to allocate %zu bytes for arena", byte_count);
    }
    *arena = (arena_t){.data = data, .cursor = data, .end = (uint8_t*)data + byte_count};
}

void* arena_malloc(arena_t* arena, size_t byte_count){
    void* temp = arena->cursor;
    arena->cursor += byte_count;
    if(arena->cursor > arena->end){
        return NULL;
    }
    return temp;
}

char* arena_strdup(arena_t* arena, char* str){
    char* result = arena->cursor;
    while(*str != '\0'){
        *(char*)(arena->cursor) = *str;
        arena->cursor++;
        str++;
        if(arena->cursor == arena->end){
            printf("can't fit string %s in allocated memory\n", str);
            return NULL;
        }
    }
    *((char*)arena->cursor) = *str;
    arena->cursor++;
    return result;
}

void arena_clear(arena_t* arena){
    arena->cursor = arena->data;
}

void arena_destroy(arena_t* arena){
    free(arena->data);
    arena->data = NULL;
    arena->cursor = NULL;
    arena->end = NULL;
}