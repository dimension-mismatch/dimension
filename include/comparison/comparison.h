#pragma once
#include <constructs.h>

bool type_identifier_compare(type_identifier_t* a, type_identifier_t* b);
bool pattern_entry_compare(pattern_entry_t* a, pattern_entry_t* b);

bool expression_compare(expression_t* a, expression_t* b);

bool pattern_type_compare(pattern_type_t* a, pattern_type_t* b);

bool pattern_value_compare(pattern_value_t* a, pattern_value_t* b);

bool pattern_variable_compare(pattern_variable_t* a, pattern_variable_t* b);