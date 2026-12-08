#include <construct_utils.h>
#include <constructs.h>
#include <context.h>
#include <tokens/tokenizer.h>
#include <dimension-IR/ir_construct_utils.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>



void destroy_block(block_t* block){
  DESTROY_ARRAY(block, line_count, lines, expression)
}

void destroy_expression(expression_t* exp){
  switch(exp->type){
    case EXP_FUNCTION_CALL:
      DESTROY_ARRAY(exp, function_call.exp_count, function_call.exp_args, expression)
      break;
    case EXP_VALUE_LITERAL:
      if(exp->value_literal.type == VAL_STRING){
        free(exp->value_literal.s);
        exp->value_literal.s = NULL;
      }
      break;
    case EXP_VECTOR:
      DESTROY_ARRAY(exp, vector.component_count, vector.components, expression)
      break;
    case EXP_READ_VAR:
      break;
  }
}

void destroy_dimension_array(dimension_array_t* array){
  DESTROY_ARRAY(array, dimension_count, dimensions, expression)
}

void destroy_type_identifier(type_identifier_t* type){
  destroy_dimension_array(&type->dimensions);
  switch(type->type){
    case TYPE_ID_CALL:
      DESTROY_ARRAY(type, exp_count, exp_args, expression)
      DESTROY_ARRAY(type, type_count, type_args, type_identifier)
      break;
    case TYPE_ID_RAW_BITS:
      destroy_expression(&type->size);
      break;
    case TYPE_ID_VECTOR:
      DESTROY_ARRAY(type, component_count, components, type_identifier)
      break;
  }
}
void destroy_type_entry(type_entry_t* entry){
  if(entry->is_vector){
    DESTROY_ARRAY(entry, subvector.component_count, subvector.components, type_entry)
  }
  else{
    destroy_type_identifier(&entry->base);
  }
}
void destroy_type_declaration(type_declaration_t* typedec){
  destroy_pattern(&typedec->match_pattern);
  destroy_type_entry(&typedec->entry);
  if(!typedec->is_static_size){
//    destroy_program(&typedec->compute_size);
  }
}

void destroy_variable_declaration(variable_declaration_t* vardec){
  vardec->var_name = NULL;
  destroy_type_identifier(&vardec->type);
}
void destroy_pattern_value(pattern_value_t* pval){
  if(pval->is_param){
    destroy_pattern_variable(&pval->param);
  }
  else{
    destroy_expression(&pval->base_value);
  }
}
void destroy_pattern_dimension_array(pattern_dimension_array_t* array){
  DESTROY_ARRAY(array, dimension_count, dimensions, pattern_value)
}

void destroy_pattern_type(pattern_type_t* ptype){
  if(!ptype) return;
  destroy_pattern_dimension_array(&ptype->dimensions);

  if(ptype->is_param){
    
  }
  else{
    switch(ptype->type){
    case TYPE_ID_CALL:
      DESTROY_ARRAY(ptype, exp_count, exp_args, pattern_value)
      DESTROY_ARRAY(ptype, type_count, type_args, pattern_type)
      break;
    case TYPE_ID_RAW_BITS:
      destroy_pattern_value(ptype->size);
      free(ptype->size);
      break;
    case TYPE_ID_VECTOR:
      DESTROY_ARRAY(ptype, component_count, components, pattern_type)
      break;
  }
  }
}
void destroy_pattern_variable(pattern_variable_t* pvar){
  if(!pvar) return;
  // free(pvar->name);
  // pvar->name = NULL;
  destroy_pattern_type(&pvar->type);
}
void destroy_pattern_entry(pattern_entry_t* pentry){
  if(!pentry) return;

  switch(pentry->type){
    case PATTERN_IDENTIFIER:
      break;
    case PATTERN_VARIABLE:
      destroy_pattern_variable(&pentry->variable);
      break;
    case PATTERN_TYPE:
      destroy_pattern_type(&pentry->pattern_type);
      break;
  }
}
void destroy_pattern(pattern_t* pattern){
  DESTROY_ARRAY(pattern, entry_count, entries, pattern_entry)
}
void destroy_function_definition(function_definition_t* fn_def){

  destroy_pattern(&fn_def->match);

  if(fn_def->is_IR){
//    destroy_program(&fn_def->ir);
  }
  else{
    destroy_block(&fn_def->body);
  }
}

#define COPY_ARRAY(DST, SRC, COUNT_FIELD, ARRAY_FIELD, TYPE) DST -> COUNT_FIELD = SRC -> COUNT_FIELD; \
DST -> ARRAY_FIELD = malloc(DST -> COUNT_FIELD * sizeof(TYPE ## _t)); \
for(int i = 0; i < SRC->COUNT_FIELD; i++){ \
  copy_ ## TYPE(DST->ARRAY_FIELD + i, SRC->ARRAY_FIELD + i); \
}\

void copy_block(block_t *new, block_t *block){
  COPY_ARRAY(new, block, line_count, lines, expression)
}


void copy_expression(expression_t *new, expression_t *exp){
  new->type = exp->type;
  new->hash = exp->hash;
  switch(new->type){
    case EXP_FUNCTION_CALL:
      new->function_call.fn_id = exp->function_call.fn_id;
      COPY_ARRAY(new, exp, function_call.exp_count, function_call.exp_args, expression)
      COPY_ARRAY(new, exp, function_call.type_count, function_call.type_args, type_identifier)
      break;
    case EXP_READ_VAR:
      new->read_var_id = exp->read_var_id;
      break;
    case EXP_VALUE_LITERAL:
      new->value_literal = exp->value_literal;
      break;
    case EXP_VECTOR:
      COPY_ARRAY(new, exp, vector.component_count, vector.components, expression)
      break;
  }
}

void copy_dimension_array(dimension_array_t* new, dimension_array_t* array){
  COPY_ARRAY(new, array, dimension_count, dimensions, expression)
}

void copy_type_identifier(type_identifier_t *new, type_identifier_t *type){
  new->hash = type->hash;
  copy_dimension_array(&new->dimensions, &type->dimensions);
  new->type = type->type;
  switch(new->type){
    case TYPE_ID_CALL:
      new->type_id = type->type_id;
      COPY_ARRAY(new, type, exp_count, exp_args, expression)
      COPY_ARRAY(new, type, type_count, type_args, type_identifier)
      break;
    case TYPE_ID_RAW_BITS:
      copy_expression(&new->size, &type->size);
      break;
    case TYPE_ID_VECTOR:
      COPY_ARRAY(new, type, component_count, components, type_identifier)
      break;
  }
}
void copy_type_entry(type_entry_t* new, type_entry_t* entry){
  new->is_vector = entry->is_vector;
  new->name = entry->name;
  new->const_lvl = entry->const_lvl;
  if(entry->is_vector){
    new->subvector.is_enum = entry->subvector.is_enum;
    COPY_ARRAY(new, entry, subvector.component_count, subvector.components, type_entry)
  }
  else{
    copy_type_identifier(&new->base, &entry->base);
  }
}

void copy_type_declaration(type_declaration_t *new, type_declaration_t *typedec){
  new->is_static_size = typedec->is_static_size;
  new->size = typedec->size;
  new->is_is = typedec->is_is;
  copy_pattern(&new->match_pattern, &typedec->match_pattern);
  copy_type_entry(&new->entry, &typedec->entry);
}
void copy_variable_declaration(variable_declaration_t *new, variable_declaration_t *vardec){
  new->constant_lvl = vardec->constant_lvl;
  new->var_name = vardec->var_name;
  copy_type_identifier(&new->type, &vardec->type);
  //strcpy(new->var_name, vardec->var_name);
}
void copy_pattern_value(pattern_value_t* new, pattern_value_t* pval){
  new->is_param = pval->is_param;
  if(new->is_param){
    copy_pattern_variable(&new->param, &pval->param);
  }
  else{
    copy_expression(&new->base_value, &pval->base_value);
  }
}

void copy_pattern_dimension_array(pattern_dimension_array_t* new, pattern_dimension_array_t* array){
  COPY_ARRAY(new, array, dimension_count, dimensions, pattern_value)
}

void copy_pattern_type(pattern_type_t* new, pattern_type_t* ptype){
  new->is_param = ptype->is_param;
  copy_pattern_dimension_array(&new->dimensions, &ptype->dimensions);
  
  if(new->is_param){
    
  }
  else{
    new->type = ptype->type;
    switch(new->type){
      case TYPE_ID_CALL:
        new->type_id = ptype->type_id;
        COPY_ARRAY(new, ptype, type_count, type_args, pattern_type)
        COPY_ARRAY(new, ptype, exp_count, exp_args, pattern_value)
        break;
      case TYPE_ID_VECTOR:
        COPY_ARRAY(new, ptype, component_count, components, pattern_type)
        break;
      case TYPE_ID_RAW_BITS:
        new->size = malloc(sizeof(pattern_value_t));
        copy_pattern_value(new->size, ptype->size);
        break;
    }
  }
}

void copy_pattern_variable(pattern_variable_t* new, pattern_variable_t* pvar){
  new->constant_lvl = pvar->constant_lvl;
  copy_pattern_type(&new->type, &pvar->type);
}

void copy_pattern_entry(pattern_entry_t* new, pattern_entry_t* pattern){
  new->type = pattern->type;
  switch(new->type){
    case PATTERN_IDENTIFIER:
      new->identifier = pattern->identifier;
      break;
    case PATTERN_VARIABLE:
      copy_pattern_variable(&new->variable, &pattern->variable);
      break;
    case PATTERN_TYPE:
      copy_pattern_type(&new->pattern_type, &pattern->pattern_type);
      break;
  }
}

void copy_pattern(pattern_t *new, pattern_t *pattern){
  new->entry_count = pattern->entry_count;
  new->entries = malloc(new->entry_count * sizeof(pattern_entry_t));
  for(int i = 0; i < new->entry_count; i++){
    copy_pattern_entry(new->entries + i, pattern->entries + i);
  }
}

void copy_function_definition(function_definition_t *new, function_definition_t *fn_def){
  new->is_IR = fn_def->is_IR;
  new->priority = fn_def->priority;
  copy_type_identifier(&new->return_type, &fn_def->return_type);
  if(new->is_IR){
    //yeah im not gonna implement this i dont think I ever use this function anyways
  }
  else{
    copy_block(&new->body, &fn_def->body);
  }
}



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