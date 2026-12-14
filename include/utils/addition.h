#pragma once
#include <constructs.h>

expression_t* add_dimension(dimension_array_t* array);

pattern_value_t *add_pattern_dimension(pattern_dimension_array_t *array);

pattern_entry_t* add_pattern_entry(pattern_t* pattern);

type_entry_t* add_vector_component(type_entry_t* entry);

expression_t* add_line(block_t* block);

void merge_dimensions(dimension_array_t* dst, dimension_array_t* src);