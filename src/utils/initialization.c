#include <utils/initialization.h>
#include <hash_table/construct_hashing.h>
#include <tokens/tokenizer.h>
#include <utils/addition.h>
#include <builtins.h>

#include <stdlib.h>

void init_expression_char(expression_t* exp, char c){
  *exp = (expression_t){.type = EXP_VALUE_LITERAL, 
  .value_literal = {.type = VAL_CHAR, .c = c}};
  hash_expression(exp);
}
void init_expression_int(expression_t* exp, int64_t i){
  *exp = (expression_t){.type = EXP_VALUE_LITERAL, 
  .value_literal = { .type = VAL_INT, .i = i}};
  hash_expression(exp);
}
void init_expression_unsigned(expression_t* exp, uint64_t u){
  *exp = (expression_t){.type = EXP_VALUE_LITERAL, 
  .value_literal = { .type = VAL_UNSIGNED, .i = u}};
  hash_expression(exp);
}
void init_expression_float(expression_t* exp, double f){
  *exp = (expression_t){.type = EXP_VALUE_LITERAL, 
  .value_literal = { .type = VAL_FLOAT, .f = f}};
  hash_expression(exp);
}

//Takes ownership of the string
void init_expression_string(expression_t* exp, char* s){
  *exp = (expression_t){.type = EXP_VALUE_LITERAL, 
  .value_literal = { .type = VAL_STRING, .s = s}};
  hash_expression(exp);
}

void init_expression_literal_token(expression_t* exp, token_t* token){
  *exp = (expression_t){.type = EXP_VALUE_LITERAL};
  switch(token->type){
    case TK_NUMERIC:
      switch(token->number.type){
        case NUM_FLOAT:
        case NUM_SCI_FLOAT:
          exp->value_literal.type = VAL_FLOAT;
          exp->value_literal.f = token->number.float_literal;
          break;
        default:
          exp->value_literal.type = VAL_UNSIGNED;
          exp->value_literal.u = token->number.int_literal;
          break;
      }
      break;
    case TK_CHAR:
      init_expression_char(exp, token->content[0]);
      break;
    case TK_STRING:
      init_expression_string(exp, token->content);
      token->content = NULL;
      break;
    default:
      init_expression_int(exp, 0);
      break;
  }
  hash_expression(exp);
}

void init_expression_var_read(expression_t* exp, uint16_t var_id){
    *exp = (expression_t){.type = EXP_READ_VAR, 
    .read_var_id = var_id};
    hash_expression(exp);
}

//Will need to be hashed once the parameters are filled in
void init_expression_fn_call(expression_t* exp, uint16_t fn_id, uint8_t arg_c, uint8_t type_arg_c){
  *exp = (expression_t){.type = EXP_FUNCTION_CALL, 
  .function_call = {
    .fn_id = fn_id, 
    .exp_count = arg_c,
    .type_count = type_arg_c,
    .exp_args = malloc(arg_c * sizeof(expression_t)),
    .type_args = malloc(arg_c * sizeof(type_identifier_t))}};
}

void init_expression_field(expression_t* exp, int field){
  *exp = (expression_t){.type = EXP_FIELD, .read_var_id = field};
}

//Will need to be hashed once components are filled in
void init_expression_vector(expression_t* exp, uint16_t component_c){
  *exp = (expression_t){.type = EXP_VECTOR,
  .vector = {
    .component_count = component_c,
    .components = malloc(component_c * sizeof(expression_t))
  }};
}

//Will need to be hashed once the parameters are filled in
void init_type_identifier_call(type_identifier_t* type, uint16_t type_id, uint8_t arg_c, uint8_t type_arg_c){
  *type = (type_identifier_t){
    .dimensions = {.dimension_count = 0, .dimensions = NULL},
    .type = TYPE_ID_CALL, 
    .type_id = type_id,
    .exp_count = arg_c,
    .type_count = type_arg_c,
    .exp_args = arg_c == 0? NULL : malloc(arg_c * sizeof(expression_t)),
    .type_args = type_arg_c == 0? NULL :  malloc(type_arg_c * sizeof(type_identifier_t))};
}


void init_type_identifier_raw_bits(type_identifier_t* type, uint64_t size){
  *type = (type_identifier_t){
    .dimensions = {.dimension_count = 0, .dimensions = NULL},
    .type = TYPE_ID_RAW_BITS,
  };
  init_expression_unsigned(&type->size, size);
  hash_type_identifier(type);
}

void init_type_identifier_vector(type_identifier_t* type, uint16_t arg_c){
  *type = (type_identifier_t){
    .dimensions = {.dimension_count = 0, .dimensions = NULL},
    .type = TYPE_ID_VECTOR,
    .component_count = arg_c,
    .components = arg_c == 0? NULL : malloc(arg_c * sizeof(type_identifier_t))
  };
}

void init_type_identifier_to_field(type_identifier_t* t){
  init_type_identifier_call(t, FIELD_T, 0, 0);
}

void init_pattern_type_call(pattern_type_t* type, uint16_t type_id, uint8_t arg_c, uint8_t type_arg_c){
  *type = (pattern_type_t){
  .dimensions = {.dimension_count = 0, .dimensions = NULL},
  .is_param = false,
  .type = TYPE_ID_CALL, 
  .type_id = type_id,
  .exp_count = arg_c,
  .type_count = type_arg_c,
  .exp_args = arg_c == 0? NULL : malloc(arg_c * sizeof(pattern_value_t)),
  .type_args = type_arg_c == 0? NULL : malloc(type_arg_c * sizeof(pattern_type_t))};
}


void init_pattern_type_raw_bits(pattern_type_t* type, uint64_t size){
  *type = (pattern_type_t){
    .dimensions = {.dimension_count = 0, .dimensions = NULL},
    .type = TYPE_ID_RAW_BITS, 
    .size = malloc(sizeof(pattern_value_t))
  };
  type->size->is_param = false;
  init_expression_unsigned(&type->size->base_value, size);
  hash_pattern_type(type);
}


void patternify_expression(pattern_value_t* result, expression_t* exp){
  result->is_param = false;
  result->base_value = *exp;
}
void patternify_dimension_array(pattern_dimension_array_t* result, dimension_array_t* array){
  result->dimension_count = array->dimension_count;
  result->dimensions = malloc(result->dimension_count * sizeof(pattern_value_t));

  for(int i = 0; i < result->dimension_count; i++){
    patternify_expression(result->dimensions + i, array->dimensions + i);
  }
  free(array->dimensions);
  array->dimension_count = 0;
}
void patternify_type_id(pattern_type_t* result, type_identifier_t* type){
  pattern_dimension_array_t d = {.dimension_count = 0, .dimensions = NULL};
  //patternify_dimension_array(&d, &type->dimensions);
  result->type = type->type;
  result->is_param = false;
  switch(result->type){
    case TYPE_ID_CALL:
      init_pattern_type_call(result, type->type_id, type->exp_count, type->type_count);
      for(int i = 0; i < result->exp_count; i++){
        patternify_expression(result->exp_args + i, type->exp_args + i);
      }
      free(type->exp_args);
      type->exp_count = 0;
      for(int i = 0; i < result->type_count; i++){
        patternify_type_id(result->type_args + i, type->type_args + i);
      }
      free(type->type_args);
      type->type_count = 0;
      break;
    case TYPE_ID_RAW_BITS:
      result->size = malloc(sizeof(pattern_value_t));
      patternify_expression(result->size, &type->size);
      break;
    case TYPE_ID_VECTOR:
      result->component_count = type->component_count;
      result->components = malloc(result->component_count * sizeof(pattern_type_t));
      for(int i = 0; i < result->component_count; i++){
        patternify_type_id(result->components + i, type->components + i);
      }
      free(type->components);
      type->component_count = 0;
      break;
  }
  result->dimensions = d;
  hash_pattern_type(result);
}

void init_pattern_identifier(pattern_t* p, int id){
  p->entries = NULL;
  p->entry_count = 0;
  pattern_entry_t* entry = add_pattern_entry(p);
  entry->type = PATTERN_IDENTIFIER;
  entry->identifier = id;
}