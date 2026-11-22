#include <printing.h>
#include <constructs.h>
#include <colors.h>
#include <dimension-IR/ir_construct_utils.h>

#include <stdio.h>


void print_block(block_t* block, context_t* context){
  if(!block) return;
  for(int i = 0; i < block->line_count; i++){
    print_expression(&block->lines[i], context);
  }
}

void print_pattern_with_args(pattern_t* pattern, expression_t* args, type_identifier_t* type_args, context_t* context){
    int arg_i = 0;
    int type_arg_i = 0;
      
    for(int i = 0; i < pattern->entry_count; i++){
        switch(pattern->entries[i].type){
            case PATTERN_EXP : 
            case PATTERN_IDENTIFIER :
                print_pattern_entry(pattern->entries + i, context);
                break;
            case PATTERN_VARIABLE:
                printf("(");
                print_expression(args + arg_i++, context);
                printf(")");
                break;
            case PATTERN_TYPE:
                print_type_identifier(type_args + type_arg_i++, context);
                break;
        }
    }
}

void print_pattern_with_pattern_args(pattern_t* pattern, pattern_value_t* args, pattern_type_t* type_args, context_t* context){
    int arg_i = 0;
    int type_arg_i = 0;
      
    for(int i = 0; i < pattern->entry_count; i++){
        switch(pattern->entries[i].type){
            case PATTERN_EXP : 
            case PATTERN_IDENTIFIER :
                print_pattern_entry(pattern->entries + i, context);
                break;
            case PATTERN_VARIABLE:
                printf("(");
                print_pattern_value(args + arg_i++, context);
                printf(")");
                break;
            case PATTERN_TYPE:
                print_pattern_type(type_args + type_arg_i++, context);
                break;
        }
    }
}

void print_expression(expression_t* exp, context_t* context){
  if(!exp){
    printf(BLACK "[NULL]" RESET_COLOR);
    return;
  }
  
  switch(exp->type){
    case EXP_FUNCTION_CALL:{
      function_definition_t* def = function_lookup(context, exp->function_call.fn_id);
      print_pattern_with_args(&def->match, exp->function_call.params, exp->function_call.type_args, context);
      break;
    }
    case EXP_VALUE_LITERAL:
      switch(exp->value_literal.type){
        case VAL_INT:
          printf(YELLOW "%i" RESET_COLOR, exp->value_literal.i);
          break;
        case VAL_UNSIGNED:
          printf(YELLOW "%u" RESET_COLOR, exp->value_literal.i);
          break;
        case VAL_FLOAT:
          printf(YELLOW "%f" RESET_COLOR, exp->value_literal.f);
          break;
        case VAL_CHAR:
          printf(WHITE "'%c'" RESET_COLOR, exp->value_literal.c);
          break;
        case VAL_STRING:
          printf(WHITE "\"%s\"" RESET_COLOR, exp->value_literal.s);
          break;
      }
      break;
    case EXP_VECTOR:
      printf("(");
      for(int i = 0; i < exp->vector.num_params; i++){
        if(i > 0){
          printf(",");
        }
        print_expression(&exp->vector.params + i, context);
      }
      printf(")");
      break;
    case EXP_READ_VAR:{
      char* name = variable_lookup(context, exp->read_var_id)->var_name;
      printf(GREEN "%s" RESET_COLOR, name);
      break;
    } 
  }
}

void print_dimension_array(dimension_array_t* array, context_t* context){
  for(int i = 0; i < array->dimension_count; i++){
    printf("(");
    print_expression(array->dimensions + i, context);
    printf(")" MAGENTA "*" RESET_COLOR);
  }
}


void print_type_identifier(type_identifier_t* type, context_t* context){
  if(!type) return;
  print_dimension_array(&type->dimensions, context);
  switch(type->body.type){
    case TYPE_ID_RAW_BITS: {
        printf("[");
        print_expression(&type->body.size, context);
        printf("]");
        return;
    }
    case TYPE_ID_VECTOR: {
        printf("(");
        for(int i = 0; i < type->body.component_count; i++){
            print_type_identifier(type->body.components + i, context);
            printf(", ");
        }
        printf(")");
    }
    case TYPE_ID_CALL: {
        type_declaration_t* def = type_lookup(context, type->body.type_id);
        printf("[");
        print_pattern_with_args(&def->match_pattern, type->body.exp_args,type->body.type_args, context);
        printf("]");
    }
  }
}

void print_type_entry(type_entry_t* entry, context_t* context){
  if(entry->is_vector){
    printf(" %i components\n", entry->subvector.component_count);
    if(entry->subvector.name){
      printf(MAGENTA "%s" BLUE, entry->subvector.name);
      for(int i = 0; i < entry->subvector.const_lvl + 1; i++){
        printf(":");
      }
    }
    printf(CYAN);
    printf(entry->subvector.is_enum ? " oneof" : " ");
    printf(RESET_COLOR "(");
    for(int i = 0; i < entry->subvector.component_count; i++){
      print_type_entry(entry->subvector.components + i, context);
      if(i + 1 < entry->subvector.component_count) printf(", ");
    }
    printf(")");
  }
  else{
    if(entry->base.var_name){
      if(entry->base.type.body.type == TYPE_ID_RAW_BITS && entry->base.type.body.size.value_literal.u == 0){
        printf(MAGENTA "%s" RESET_COLOR, entry->base.var_name);
      }
      else{
        print_variable_declaration(&entry->base, context);
      }
    }
    else{
      print_type_identifier(&entry->base.type, context);
    }
  }
}

void print_type_declaration(type_declaration_t* typedec, context_t* context){
  if(!typedec) return;
  printf(CYAN "TYPE [" RESET_COLOR);
  print_pattern(typedec->match_pattern, context);
  printf(CYAN "] %s ", typedec->is_is ? "is" : "has");
  print_type_entry(&typedec->entry, context);
  if(typedec->is_static_size){
    printf(" (%lu Bytes)", typedec->size);
    return;
  }
  printf("\n Size Program: \n");
  print_program(&typedec->compute_size);
}

void print_variable_declaration(variable_declaration_t* vardec, context_t* context){
  if(!vardec) return;
  if(vardec->var_name){
    printf(MAGENTA "%s " RESET_COLOR BLUE, vardec->var_name);
    for(int i = 0; i < vardec->constant_lvl + 1; i++){
      printf(":");
    }
    printf(RESET_COLOR);
  }
  print_type_identifier(&vardec->type, context);
}

void print_pattern_value(pattern_value_t* pval, context_t* context){
  printf("(");
  if(pval->is_param){
    print_pattern_variable(pval->param, context);
  }
  else{
    print_expression(pval->base_value, context);
  }
  printf(")");
}
void print_pattern_dimension_array(pattern_dimension_array_t* array, context_t* context){
  for(int i = 0; i < array->dimension_count; i++){
    print_pattern_value(array->dimensions + i, context);
    printf(MAGENTA "*" RESET_COLOR);
  }
}
void print_pattern_type(pattern_type_t* ptype, context_t* context){
    if(!ptype) return;
    print_pattern_dimension_array(&ptype->dimensions, context);
    if(ptype->is_param){
        print_type_identifier(&ptype->param_type, context);
        return;
    }

    switch(ptype->body.type){
        case TYPE_ID_RAW_BITS: {
            printf("[");
            print_expression(&ptype->body.size, context);
            printf("]");
            break;
        }
        case TYPE_ID_VECTOR: {
            printf("(");
            for(int i = 0; i < ptype->body.component_count; i++){
                print_pattern_variable(ptype->body.components + i, context);
                printf(", ");
            }
            printf(")");
            break;
        }
        case TYPE_ID_CALL: {
            type_declaration_t* dec = type_lookup(context, ptype->body.type_id);
            printf("[");
            print_pattern_with_pattern_args(dec->match_pattern, ptype->body.exp_args, ptype->body.type_args, context);
            printf("]");
            break;
        }
    }

   
  
}
void print_pattern_variable(pattern_variable_t* pvar, context_t* context){
  if(!pvar) return;
  
  for(int i = 0; i < pvar->constant_lvl + 1; i++){
    printf(":");
  }
  printf(RESET_COLOR);
  print_pattern_type(&pvar->type, context);
}
void print_pattern_entry(pattern_entry_t* pentry, context_t* context){
  if(!pentry) return;
  switch(pentry->type){
    case PATTERN_IDENTIFIER: {
      printf(WHITE "%s" RESET_COLOR, pentry->identifier);
      break;
    }
    case PATTERN_VARIABLE:
      printf("(");
      print_pattern_variable(&pentry->variable, context);
      printf(")");
      break;
    case PATTERN_TYPE: 
      print_pattern_type(&pentry->pattern_type, context);
      break;
    case PATTERN_EXP:
      print_expression(&pentry->exp, context);
      break;
  }
}
void print_pattern(pattern_t* pattern, context_t* context){
  for(int i = 0; i < pattern->entry_count; i++){
    print_pattern_entry(pattern->entries + i, context);
    printf(" ");
  }
 // printf(" (%i total parameters)", pattern->param_count);
}
void print_function_definition(function_definition_t* fn_def, context_t* context){
  printf(GREEN "FUNCTION: \n" RESET_COLOR);
  printf("   MATCHES: ");
  print_pattern(&fn_def->match, context);
  printf(" (Priority %i)", fn_def->priority);
  printf("\n   RETURNS: ");
  print_type_identifier(&fn_def->return_type, context);
  if(fn_def->is_IR){
    printf("\n   DOES (IR): \n");
    print_program(&fn_def->ir);
  }
  else{
    print_block(&fn_def->body, context);
  }
  
} 