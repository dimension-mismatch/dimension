#pragma once
#include <stdbool.h>
#include <tokens/tokenizer.h>
#include <context.h>

bool detect_var_declaration(tokenizer_t* tkzr);

bool detect_type_declaration(tokenizer_t* tkzr);

bool detect_fn_declaration(tokenizer_t* tkzr);

void parse_var_declaration(tokenizer_t* tkzr, context_t* c);

void parse_type_declaration(tokenizer_t* tkzr, context_t* c);

void parse_fn_declaration(tokenizer_t* tkzr, context_t* c);