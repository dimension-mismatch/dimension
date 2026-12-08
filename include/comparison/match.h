#pragma once
#include <constructs.h>
#include <context.h>

bool test_pattern_type(pattern_type_t *test, type_identifier_t *subject);

bool test_pattern_variable(pattern_variable_t* test, type_identifier_t* subject_return_type, const_lvl_t subject_const_lvl);


bool compatible_const_levels(const_lvl_t slot, const_lvl_t input);