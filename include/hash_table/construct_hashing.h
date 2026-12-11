#pragma once

#include <constructs.h>

void hash_expression(expression_t* exp);

void hash_type_identifier(type_identifier_t* type);

void hash_pattern_type(pattern_type_t* type);

hash_t type_unique_ish_id(type_identifier_t* type);

hash_t pattern_type_unique_ish_id(pattern_type_t* type);