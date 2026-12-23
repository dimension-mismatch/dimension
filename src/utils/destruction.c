#include <utils/destruction.h>
#include <stdlib.h>
#include <dimension-IR/program.h>

void destroy_block(block_t* block){
  DESTROY_ARRAY(block, line_count, lines, expression)
}

void destroy_expression(expression_t* exp){
  switch(exp->type){
    case EXP_FUNCTION_CALL:
      DESTROY_ARRAY(exp, function_call.exp_count, function_call.exp_args, expression)
      DESTROY_ARRAY(exp, function_call.type_count, function_call.type_args, type_identifier)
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
    case EXP_FIELD:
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
    case TYPE_ID_PARAM:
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
    destroy_program(&typedec->compute_size);
  }
}

void destroy_variable_declaration(variable_declaration_t* vardec){
  vardec->var_name = 0;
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
    case TYPE_ID_PARAM:
      break;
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
  destroy_type_identifier(&fn_def->return_type);
  destroy_pattern(&fn_def->match);

  if(fn_def->is_IR){
    destroy_program(&fn_def->ir);
  }
  else{
    destroy_block(&fn_def->body);
  }
}