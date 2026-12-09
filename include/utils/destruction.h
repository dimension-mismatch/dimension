#pragma once

#include <constructs.h>

#define DESTROY_ARRAY(OBJ, COUNT_FIELD, ARRAY_FIELD, TYPE) \
for(int i = 0; i < OBJ->COUNT_FIELD; i++){ \
  destroy_ ## TYPE(OBJ->ARRAY_FIELD + i); \
}\
free(OBJ->ARRAY_FIELD);\
OBJ->ARRAY_FIELD = NULL;\
OBJ->COUNT_FIELD = 0;\

void destroy_block(block_t* block);
void destroy_expression(expression_t* exp);
void destroy_dimension_array(dimension_array_t* array);
void destroy_type_identifier(type_identifier_t* type);
void destroy_type_entry(type_entry_t* entry);
void destroy_type_declaration(type_declaration_t* typedec);
void destroy_variable_declaration(variable_declaration_t* vardec);
void destroy_pattern_value(pattern_value_t* pval);
void destroy_pattern_dimension_array(pattern_dimension_array_t* array);
void destroy_pattern_type(pattern_type_t* ptype);
void destroy_pattern_variable(pattern_variable_t* pvar);
void destroy_pattern_entry(pattern_entry_t* pentry);
void destroy_pattern(pattern_t* pattern);
void destroy_function_definition(function_definition_t* fn_def);