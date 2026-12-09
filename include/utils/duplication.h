#pragma once
#include <constructs.h>

#define COPY_ARRAY(DST, SRC, COUNT_FIELD, ARRAY_FIELD, TYPE) DST -> COUNT_FIELD = SRC -> COUNT_FIELD; \
DST -> ARRAY_FIELD = malloc(DST -> COUNT_FIELD * sizeof(TYPE ## _t)); \
for(int i = 0; i < SRC->COUNT_FIELD; i++){ \
  copy_ ## TYPE(DST->ARRAY_FIELD + i, SRC->ARRAY_FIELD + i); \
}\

void copy_block(block_t* new, block_t* block);
void copy_expression(expression_t* new, expression_t* exp);
void copy_dimension_array(dimension_array_t* new, dimension_array_t* array);
void copy_type_identifier(type_identifier_t* new, type_identifier_t* type);
void copy_type_entry(type_entry_t* new, type_entry_t* entry);
void copy_type_declaration(type_declaration_t* new, type_declaration_t* typedec);
void copy_variable_declaration(variable_declaration_t* new, variable_declaration_t* vardec);
void copy_pattern_value(pattern_value_t* new, pattern_value_t* pval);
void copy_pattern_dimension_array(pattern_dimension_array_t* new, pattern_dimension_array_t* array);
void copy_pattern_type(pattern_type_t* new, pattern_type_t* ptype);
void copy_pattern_variable(pattern_variable_t* new, pattern_variable_t* pvar);
void copy_pattern_entry(pattern_entry_t* new, pattern_entry_t* pentry);
void copy_pattern(pattern_t* new, pattern_t* pattern);
void copy_function_definition(function_definition_t* new, function_definition_t* fn_def);

