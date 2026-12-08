#pragma once
#include <constructs.h>
#include <tokens/tokenizer.h>
#include <context.h>

void parse_line(tokenizer_t* tkzr, context_t* c, expression_t* result);

void parse_expression(tokenizer_t* tkzr, context_t* c, expression_t* result, type_identifier_t* return_type);

void parse_type_identifier(tokenizer_t* tkzr, context_t* c, type_identifier_t* result);

void parse_one_line_function_body(tokenizer_t* tkzr, context_t* c, expression_t* result, type_identifier_t* return_type);

bool detect_type_identifier(tokenizer_t* tkzr);