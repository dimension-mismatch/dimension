#include <utils/printing.h>
#include <constructs.h>
#include <colors.h>
#include <dimension-IR/ir_printing.h>

#include <stdio.h>
#include <stdlib.h>

#include <hash_table/construct_hashing.h>

void print_block(block_t* block, context_t* context){
  if(!block) return;
  for(int i = 0; i < block->line_count; i++){
    print_expression(&block->lines[i], context);
    printf("\n");
  }
}

void print_pattern_with_args(pattern_t* pattern, expression_t* args, type_identifier_t* type_args, context_t* context){
    int arg_i = 0;
    int type_arg_i = 0;
      
    for(int i = 0; i < pattern->entry_count; i++){
        switch(pattern->entries[i].type){
            case PATTERN_IDENTIFIER :
                print_pattern_entry(pattern->entries + i, context);
                break;
            case PATTERN_VARIABLE:
                print_expression(args + arg_i++, context);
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
            case PATTERN_IDENTIFIER :
                print_pattern_entry(pattern->entries + i, context);
                break;
            case PATTERN_VARIABLE:
                print_pattern_value(args + arg_i++, context);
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
      printf("(");
      print_pattern_with_args(&def->match, exp->function_call.exp_args, exp->function_call.type_args, context);
      printf(")");
      break;
    }
    case EXP_VALUE_LITERAL:
      switch(exp->value_literal.type){
        case VAL_INT:
          printf(YELLOW "%li" RESET_COLOR, exp->value_literal.i);
          break;
        case VAL_UNSIGNED:
          printf(YELLOW "%ld" RESET_COLOR, exp->value_literal.i);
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
      for(int i = 0; i < exp->vector.component_count; i++){
        if(i > 0){
          printf(",");
        }
        print_expression(exp->vector.components + i, context);
      }
      printf(")");
      break;
    case EXP_READ_VAR:{
      variable_declaration_t* var = variable_lookup(context, exp->read_var_id);
      if(!var){
        printf(GREEN "_" RESET_COLOR);
        return;
      }
      int name = var->var_name;
      printf(GREEN "%s" RESET_COLOR, symbol_table_lookup(&context->symbols, name));
      break;
    } 
    case EXP_FIELD:
      printf(MAGENTA "%s" RESET_COLOR, symbol_table_lookup(&context->symbols, exp->read_var_id));
      break;
  }
}

void print_dimension_array(dimension_array_t* array, context_t* context){
  for(int i = 0; i < array->dimension_count; i++){
    bool wrap = array->dimensions[i].type != EXP_VALUE_LITERAL;
    if(wrap) printf("(");
    print_expression(array->dimensions + i, context);
    if(wrap) printf(")");
    printf(MAGENTA "*" RESET_COLOR);
  }
}


void print_type_identifier(type_identifier_t* type, context_t* context){
  if(!type) return;
  print_dimension_array(&type->dimensions, context);
  switch(type->type){
    case TYPE_ID_RAW_BITS: {
      printf("[");
      print_expression(&type->size, context);
      printf("]");
      return;
    }
    case TYPE_ID_VECTOR: {
      printf("(");
      for(int i = 0; i < type->component_count; i++){
          print_type_identifier(type->components + i, context);
          printf(", ");
      }
      printf(")");
    }
    case TYPE_ID_CALL: {
      type_declaration_t* def = type_lookup(context, type->type_id);
      printf("[");
      print_pattern_with_args(&def->match_pattern, type->exp_args,type->type_args, context);
      printf("]");
      break;
    }
    case TYPE_ID_PARAM: {
      int name = variable_lookup(context, type->read_var_id)->var_name;
      printf("[" GREEN "%s" RESET_COLOR "]", symbol_table_lookup(&context->symbols, name));
    }
  }
}

void print_type_entry(type_entry_t* entry, context_t* context){
  if(entry->name){
    printf(MAGENTA "%s" RESET_COLOR, symbol_table_lookup(&context->symbols, entry->name));
    if(entry->is_vector && entry->subvector.component_count == 0){
      return;
    }
    printf(BLUE);
    for(int i = 0; i < entry->const_lvl + 1; i++) printf(":");
    
    printf(RESET_COLOR);
  }
  if(entry->is_vector){
    //printf(" %i components\n", entry->subvector.component_count);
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
    print_type_identifier(&entry->base, context);
  }
}

void print_type_declaration(type_declaration_t* typedec, context_t* context){
  if(!typedec) return;
  printf(CYAN "[" RESET_COLOR);
  print_pattern(&typedec->match_pattern, context);
  printf(CYAN "] %s " RESET_COLOR, typedec->is_is ? "is" : "has");
  print_type_entry(&typedec->entry, context);
  if(typedec->is_static_size){
    printf(" (%lu Bytes)", typedec->size);
    return;
  }
  printf(" (Variable size)");
}

void print_variable_declaration(variable_declaration_t* vardec, context_t* context){
  if(!vardec) return;
  if(vardec->var_name){
    printf(MAGENTA "%s " RESET_COLOR BLUE, symbol_table_lookup(&context->symbols, vardec->var_name));
    for(int i = 0; i < vardec->constant_lvl + 1; i++){
      printf(":");
    }
    printf(RESET_COLOR);
  }
  print_type_identifier(&vardec->type, context);
}

void print_pattern_value(pattern_value_t* pval, context_t* context){
  if(pval->is_param){
    printf("(");
    print_pattern_variable(&pval->param, context);
    printf(")");
  }
  else{
    print_expression(&pval->base_value, context);
  }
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
  switch(ptype->type){
    case TYPE_ID_RAW_BITS: {
      printf(CYAN "[" RESET_COLOR);
      print_pattern_value(ptype->size, context);
      printf(CYAN "]" RESET_COLOR);
      break;
    }
    case TYPE_ID_VECTOR: {
      printf(BLUE "(" RESET_COLOR);
      for(int i = 0; i < ptype->component_count; i++){
        print_pattern_type(ptype->components + i, context);

        if(i < ptype->component_count - 1)  printf(", ");
      }
      printf(BLUE ")" RESET_COLOR);
      break;
    }
    case TYPE_ID_CALL: {
      type_declaration_t* dec = type_lookup(context, ptype->type_id);
      printf(CYAN "[" RESET_COLOR);
      print_pattern_with_pattern_args(&dec->match_pattern, ptype->exp_args, ptype->type_args, context);
      printf(CYAN "]" RESET_COLOR);
      break;
    }
    case TYPE_ID_PARAM: {
      printf(CYAN "[" GREEN);
      if(ptype->is_param){
        printf("_");
      }
      else{
        int name = variable_lookup(context, ptype->read_var_id)->var_name;
        printf("%s", symbol_table_lookup(&context->symbols, name));
      }
      printf(CYAN "]" RESET_COLOR);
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
      printf(WHITE "%s" RESET_COLOR, symbol_table_lookup(&context->symbols, pentry->identifier));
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
  }
}
void print_pattern(pattern_t* pattern, context_t* context){
  for(int i = 0; i < pattern->entry_count; i++){
    print_pattern_entry(pattern->entries + i, context);
    if(i < pattern->entry_count - 1)printf(" ");
  }
 // printf(" (%i total parameters)", pattern->param_count);
}
void print_function_definition(function_definition_t* fn_def, context_t* context){

  print_pattern(&fn_def->match, context);
  printf("  makes: ");
  print_type_identifier(&fn_def->return_type, context);
  printf(" (priority %i)", fn_def->priority);
  
  // if(fn_def->is_IR){
  //   printf("\n   DOES (IR): \n");
  //   print_program(&fn_def->ir);
  // }
  // else{
  //   print_block(&fn_def->body, context);
  // }
} 


void print_trie_match_result(trie_match_result_t* result, context_t* context){
  if(!result) return;
  switch(result->type){
    case MATCH_FUNCTION:
      printf(GREEN "FUNCTION: " RESET_COLOR);
      print_function_definition(&result->fndec, context);
      break;
    case MATCH_TYPE:
      printf(GREEN "TYPE: " RESET_COLOR);
      print_type_declaration(&result->typedec, context);
      break;
    // case MATCH_VARIABLE:
    //   printf(GREEN "VARIABLE: " RESET_COLOR);
    //   print_variable_declaration(&result->vardec, context);
    //   break;
  }
}
void print_single_trie_node(pattern_trie_node_t* node, context_t* context){
  if(node->pattern.type == PATTERN_IDENTIFIER && !node->pattern.identifier){
    printf(BLUE "[ROOT]" RESET_COLOR);
    return;
  }
  //printf(" (%p) ", node);
  print_pattern_entry(&node->pattern, context);
  if(node->match_index != NO_MATCH){
    printf(" (MATCH #%d)", node->match_index);
  }
}

void print_trie_node(pattern_trie_node_t* node, int indent, int** levels, context_t* context){
  print_single_trie_node(node, context);
  //printf(RED "   %p   " RESET_COLOR, node);
  if(node->children_count == 0){
    
    return;
  }
  

  *levels = realloc(*levels, (indent + 1) * sizeof(int));
  if(indent == 0){
    (*levels)[indent] = 7;
  }
  else{
    (*levels)[indent] = 2;
  }
  if(node->children_count == 1){
    printf(" ═> ");
    print_trie_node(node->children[0], indent + 1, levels, context);
    return;
  }
  
  for(int i = 0; i < node->children_count; i++){
    for(int d = 0; d < 2; d++){
      printf("\n");
      for(int k = 0; k < indent + 1; k++){
        //printf("%i", (*levels)[k]);
        for(int j = 0; j < (*levels)[k]; j++){
          printf(" ");
        }
        if(k < indent || d == 0){
          printf("║");
        }
      }
    }
    printf("╚> ");
    print_trie_node(node->children[i], indent + 1, levels, context);
  }
}

void print_pattern_trie(pattern_trie_t *trie, context_t* context){
  printf("DEFINITIONS:\n");
  for(int i = 0; i < trie->match_count; i++){
    print_trie_match_result(trie->matches + i, context);
    //printf(RED "   %p" RESET_COLOR, (trie->matches + i)->match);
    printf("\n");
  }
  printf("\n");
  int* levels = NULL;
  print_trie_node(trie->root, 0, &levels, context);
  free(levels);
}

void print_trie_starting_at_node(pattern_trie_node_t* node, context_t* context){
  int* levels = NULL;
  print_trie_node(node, 0, &levels, context);
  free(levels);
}


void print_variable_table(variable_table_t* vt, context_t* c){
  for(int i = 0; i < vt->table.array_size; i++){
    struct hash_entry* entry = vt->table.array + i;
    if(entry->hash > 1){
      printf("%s | -> ", symbol_table_lookup(&c->symbols, entry->int_key));

      variable_lookup_t* l = vt->lookups + entry->value;
      if(l->active_field_count > 0){
        printf("Field(%s) ", symbol_table_lookup(&c->symbols, entry->int_key));
        if(l->is_active_var){
          printf("& ");
        }
      }
      if(l->is_active_var){
        print_variable_declaration(vt->matches[l->active_var_id].vardec, c);
      }


      printf("\n");
    }
  }
}