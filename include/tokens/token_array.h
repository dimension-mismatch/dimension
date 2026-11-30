#pragma once
#include <tokens/tokenizer.h>

typedef struct{
  int token_count;
  token_t* tokens;
} token_array_t;


void init_token_array(token_array_t* tokens);

void push_token_to_array(token_array_t* array, token_t token);

void destroy_token_array(token_array_t* array);

void print_token_array(token_array_t* tokens);