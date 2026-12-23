#include <utils/duplication.h>
#include <stdlib.h>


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
    case EXP_FIELD:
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
    case TYPE_ID_PARAM:
      new->read_var_id = type->read_var_id;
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
  new->hash = ptype->hash;
  copy_pattern_dimension_array(&new->dimensions, &ptype->dimensions);
  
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
    case TYPE_ID_PARAM:
      new->is_param = ptype->is_param;
      new->read_var_id = ptype->read_var_id;
      break;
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



