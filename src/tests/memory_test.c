#include <memory/string_arena.h>
#include <stdio.h>


int main(void){
  string_arena_t strings;
  string_arena_init(&strings);

  char* copy = string_arena_strdup(&strings, "Hello, World!");

  printf("copy: \"%s\"\n", copy);

  string_arena_scope_in(&strings);
  char* copy2 = string_arena_strdup(&strings, "quick brown fox");

  printf("copy2: \"%s\"\n", copy2);

  char* c = strings.memory.data;
  while(c < (char*)strings.memory.cursor){
    if(*c == '\0') printf("\n");
    printf("%c", *c);
    c++;
  }
  string_arena_scope_out(&strings);

  char* copy3 = string_arena_strdup(&strings, "qbf");

  printf("copy3: \"%s\"\n", copy3);
  printf("copy2: \"%s\"\n", copy2);

  c = strings.memory.data;
  while(c < (char*)strings.memory.cursor){
    if(*c == '\0') printf("\n");
    printf("%c", *c);
    c++;
  }

  string_arena_destroy(&strings);
}