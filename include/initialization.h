#pragma once
#include <constructs.h>


void init_expression_char(expression_t* exp, char c);
void init_expression_int(expression_t* exp, int64_t i);
void init_expression_unsigned(expression_t* exp, uint64_t u);
void init_expression_float(expression_t* exp, double f);
void init_expression_string(expression_t* exp, char* s);

void init_expression_literal_token(expression_t* exp, token_t* token);

void init_expression_var_read(expression_t* exp, uint16_t var_id);

void init_expression_fn_call(expression_t* exp, uint16_t fn_id, uint8_t arg_c, uint8_t type_arg_c);

void init_expression_vector(expression_t* exp, uint16_t arg_c);

void init_type_identifier_call(type_identifier_t* type, uint16_t type_id, uint8_t arg_c, uint8_t type_arg_c);

void init_type_identifier_raw_bits(type_identifier_t* type, uint64_t size);

void init_type_identifier_vector(type_identifier_t* type, uint16_t arg_c);


void init_pattern_type_call(pattern_type_t* type, uint16_t type_id, uint8_t arg_c, uint8_t type_arg_c);

void init_pattern_type_raw_bits(pattern_type_t* type, uint64_t size);

void patternify_expression(pattern_value_t* result, expression_t* exp);

void patternify_dimension_array(pattern_dimension_array_t* result, dimension_array_t* array);

void patternify_type_id(pattern_type_t* result, type_identifier_t* type);