#pragma once
#include <stdint.h>
#include <stdio.h>
#include <hash_table/hash_table.h>

#define TOKEN_BUFFER_SIZE 10

typedef struct{
  int line;
  int col;
  int offset;
  bool in_IR;
}position_t;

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
  TK_INSTRUCTION,
  TK_ASSIGNMENT,

  TK_CHAR,
  TK_STRING,

  TK_DIRECTIVE,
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
  position_t pos;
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
  hash_table_t keyword_table;
  hash_table_t directive_table;
  hash_table_t instruction_table;
  position_t pos;
  token_t* buffer;
  int buffer_front;
  int buffer_back;
  int buffer_length;
}tokenizer_t;

void tokenizer_init(tokenizer_t* tokenizer, FILE* file);



void print_token_with_info(token_t* token);

void print_token(token_t* token);

token_t* current_token(tokenizer_t* tkzr);

token_t* next_token(tokenizer_t* tkzr);

token_t* lookahead_token(tokenizer_t* tkzr, int lookahead);

void destroy_token(token_t* token);

void tokenizer_destroy(tokenizer_t* tokenizer);

bool is_asterisk(token_t* token);

token_t* next_newline(tokenizer_t* tkzr);

void tokenize_at(token_t* token, tokenizer_t* tkzr, position_t pos);