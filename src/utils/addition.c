#include <utils/addition.h>
#include <stdlib.h>

//expands the array of dimensions by one and return a pointer to the new dimension
expression_t* add_dimension(dimension_array_t* array){
  int c = ++array->dimension_count;
  array->dimensions = realloc(array->dimensions, c * sizeof(expression_t));
  return array->dimensions + c - 1;
}

//expands the array of dimensions by one and returns a pointer to the newly created expression
pattern_value_t* add_pattern_dimension(pattern_dimension_array_t* array){
  int c = ++array->dimension_count;
  array->dimensions = realloc(array->dimensions, c * sizeof(pattern_value_t));
  return array->dimensions + c - 1;
}


pattern_entry_t* add_pattern_entry(pattern_t* pattern){
  int c = ++pattern->entry_count;
  pattern->entries = realloc(pattern->entries, c * sizeof(pattern_entry_t));
  return pattern->entries + c - 1;
}

type_entry_t* add_vector_component(type_entry_t* entry){
  int c = ++entry->subvector.component_count;
  entry->subvector.components = realloc(entry->subvector.components, c * sizeof(type_entry_t));
  return entry->subvector.components + c - 1;
}

expression_t* add_line(block_t* block){
  int c = ++block->line_count;
  block->lines = realloc(block->lines, c * sizeof(expression_t));
  return block->lines + c - 1;
}