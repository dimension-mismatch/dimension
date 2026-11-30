#pragma once
#include <stdint.h>
#include <stdio.h>
#include <hash_table/hash_table.h>

typedef enum{
  TK_NONE,
  TK_NUMERIC,
  TK_IDENTIFIER,

  TK_KEYWORD,

  TK_DECL,

  TK_TYPE,

  TK_VECTOR,

  TK_BLOCK,

  TK_FORCE_EXP_END,
  TK_ENDLINE,

  TK_IR,

  TK_CHAR,
  TK_STRING,
}token_type_t;

typedef enum{
  NUM_HEX_INT,
  NUM_DECIMAL_INT,
  NUM_OCTAL_INT,
  NUM_BINARY_INT,
  NUM_FLOAT,
  NUM_SCI_FLOAT
}numeric_literal_type_t;

typedef struct numeric_literal{
  numeric_literal_type_t type;
  union{
    uint64_t int_literal;
    double float_literal;
  };
}numeric_literal_t;

typedef struct token{
  int line;
  int col;
  int length;
  token_type_t type;
  char* content;
  union{
    bool is_open;
    int decl_const_lvl;
    int keyword_id;
    bool is_symbolic_identifier;
    numeric_literal_t number;
  };
}token_t;

typedef struct{
    FILE* file;
    int line;
    int col;
    hash_table_t keyword_table;
}tokenizer_t;

void tokenizer_init(tokenizer_t* tokenizer, FILE* file);

void print_token_with_info(token_t* token);

void print_token(token_t* token);

void read_token(token_t* token, tokenizer_t* tkzr);

void destroy_token(token_t* token);

void tokenizer_destroy(tokenizer_t* tokenizer);