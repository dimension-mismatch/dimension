#include <tokens/token_array.h>
#include <stdlib.h>
#include <colors.h>

void init_token_array(token_array_t* tokens){
  tokens->token_count = 0;
  tokens->tokens = NULL;
}

void push_token_to_array(token_array_t* array, token_t token){
  array->token_count++;
  array->tokens = realloc(array->tokens, array->token_count * sizeof(token_t));
  array->tokens[array->token_count - 1] = token;
}

void destroy_token_array(token_array_t* array){
  for(int i = 0; i < array->token_count; i++){
    destroy_token(array->tokens + i);
  }
  free(array->tokens);
  array->tokens = NULL;
  array->token_count = 0;
}

void print_token_array(token_array_t* tokens){
  for(int i = 0; i < tokens->token_count; i++){
    print_token_with_info(tokens->tokens + i);
    printf("\n");
  }
}