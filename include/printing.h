#pragma once
#include <constructs.h>
#include <context.h>

void print_block(block_t* block, context_t* context);
void print_expression(expression_t* exp, context_t* context);
void print_dimension_array(dimension_array_t* array, context_t* context);
void print_type_entry(type_entry_t* entry, context_t* context);
void print_type_identifier(type_identifier_t *type, context_t* context);
void print_type_declaration(type_declaration_t* typedec, context_t* context);
void print_variable_declaration(variable_declaration_t* vardec, context_t* context);
void print_pattern_value(pattern_value_t* pval, context_t* context);
void print_pattern_dimension_array(pattern_dimension_array_t* array, context_t* context);
void print_pattern_type(pattern_type_t* ptype, context_t* context);
void print_pattern_variable(pattern_variable_t* pvar, context_t* context);
void print_pattern_entry(pattern_entry_t* pentry, context_t* context);
void print_pattern(pattern_t* pattern, context_t* context);
void print_function_definition(function_definition_t* fn_def, context_t* context);