#pragma once
#include <constructs.h>

bool type_identifier_compare(type_identifier_t* a, type_identifier_t* b);
bool pattern_entry_compare(pattern_entry_t* a, pattern_entry_t* b);

bool expression_compare(expression_t* a, expression_t* b);

bool pattern_type_compare(pattern_type_t* a, pattern_type_t* b);

bool pattern_value_compare(pattern_value_t* a, pattern_value_t* b);

bool pattern_variable_compare(pattern_variable_t* a, pattern_variable_t* b);

bool type_identifier_is_raw_unsigned(type_identifier_t* t);

bool pattern_type_is_raw_unsigned(pattern_type_t* t);

bool type_identifier_is_field(type_identifier_t* t);
bool pattern_type_is_field(pattern_type_t* t);

bool type_identifier_is_type(type_identifier_t* t);

bool pattern_type_is_type(pattern_type_t* t);