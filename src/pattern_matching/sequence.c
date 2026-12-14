#include <pattern_matching/sequence.h>
#include <constructs.h>
#include <hash_table/pattern_trie.h>
#include <colors.h>
#include <utils/initialization.h>


#include <utils/printing.h>
#include <utils/duplication.h>
#include <utils/destruction.h>

#include <stdlib.h>
#include <hash_table/construct_hashing.h>

void sequence_init(sequence_t* sequence){
  sequence->entries = NULL;
  sequence->array_size = 0;
}

void sequence_entry_destroy(sequence_entry_t* entry){
  switch(entry->type){
    case SEQ_TYPE_ID:
      if(entry->type_id) destroy_type_identifier(entry->type_id);
      free(entry->type_id);
      entry->type_id = NULL;
      break;
    case SEQ_EXPRESSION:
      if(entry->exp) destroy_expression(entry->exp);
      free(entry->exp);
      entry->exp = NULL;

      if(entry->return_type) destroy_type_identifier(entry->return_type);
      free(entry->return_type);
      entry->return_type = NULL;

      break;
    case SEQ_IDENTIFIER:
    case SEQ_EMPTY:
      break;
  }
}
void sequence_destroy(sequence_t* sequence){
  //Maybe we also should destroy the entries themselves
  for(int i = 0; i < sequence->array_size; i++){
    sequence_entry_destroy(sequence->entries + i);
  }
  free(sequence->entries);
  sequence->entries = NULL;
}

void init_sequence_expression_entry(sequence_entry_t* entry){
  entry->type = SEQ_EXPRESSION;
  entry->return_type = malloc(sizeof(type_identifier_t));
  entry->exp = malloc(sizeof(expression_t));
}

void init_sequence_type_identifier_entry(sequence_entry_t* entry){
  entry->type = SEQ_TYPE_ID;
  entry->type_id = malloc(sizeof(type_identifier_t));
}

void init_sequence_identifier_entry(sequence_entry_t* entry){
  entry->type = SEQ_IDENTIFIER;
}

sequence_entry_t* push_entry(sequence_t* sequence){
  sequence->entry_count++;
  sequence->entries = realloc(sequence->entries, ++sequence->array_size * sizeof(sequence_entry_t));
  return sequence->entries + sequence->array_size - 1;
}

int next_entry(sequence_t* sequence, int i){
  i++;
  if(i < sequence->entry_count && sequence->entries[i].type == SEQ_EMPTY){
    return i + sequence->entries[i].empty_jump;
  }
  return i;
}

void remove_entry(sequence_t* seq, int i){
  seq->entry_count--;
  int span = 1;
  sequence_entry_t* entry = seq->entries + i;
  sequence_entry_t* start = entry, *end = entry;
  if(i < seq->array_size - 1){
    sequence_entry_t* next = entry + 1;
    if(next->type == SEQ_EMPTY){
      end += next->empty_jump;
      span += next->empty_jump;
    }
  }
  if(i > 0){
    sequence_entry_t* prev = entry - 1;
    if(prev->type == SEQ_EMPTY){
      start -= prev->empty_jump;
      span += prev->empty_jump;
    }
  }
  entry->type = SEQ_EMPTY;
  entry->empty_jump = 0;
  start->empty_jump = span;
  end->empty_jump = span;
}

void replace_match(sequence_t* seq, int match_index, int match_length, sequence_entry_t entry){
  seq->entries[match_index] = entry;
  int i = next_entry(seq, match_index);
  for(int j = 0; j < match_length - 1; j++){
    int next = next_entry(seq, i);
    remove_entry(seq, i);
    i = next;
  }
}


trie_match_result_t* match_sequence(pattern_trie_t* trie, sequence_t* sequence){
  pattern_trie_node_t* node = trie->root;
  for(int i = 0; i < sequence->array_size; i = next_entry(sequence, i)){
    sequence_entry_t* entry = sequence->entries + i;
    pattern_trie_node_t* next_node = NULL;
    switch(entry->type){
      case SEQ_IDENTIFIER:
        next_node = pattern_trie_node_match_identifier(node, entry->identifier);
        break;
      case SEQ_EXPRESSION:
        next_node = pattern_trie_node_match_expression(node, entry->return_type, entry->exp->const_lvl);
        break;
      case SEQ_TYPE_ID:
        next_node = pattern_trie_node_match_type_identifier(node, entry->type_id);
        break;
      default:
        break;
    }
    if(!next_node){
      return NULL;
    }
    node = next_node;
  }
  if(node->match_index == NO_MATCH){
    return NULL;
  }
  return trie->matches + node->match_index;
}





void construct_fn_call(sequence_t* seq, function_definition_t* fn, int fn_id, int entry_index){
  expression_t* new = malloc(sizeof(expression_t));
  type_identifier_t* return_type = malloc(sizeof(type_identifier_t));
  init_expression_fn_call(new, fn_id, fn->match.exp_count, fn->match.type_count);
  copy_type_identifier(return_type, &fn->return_type);

  int i = entry_index;
  int arg_c = 0, type_arg_c = 0;
  for(int j = 0; j < fn->match.entry_count; j++){
    sequence_entry_t* entry = seq->entries + i;
    switch(entry->type){
      case SEQ_EXPRESSION:
        new->function_call.exp_args[arg_c++] = *entry->exp;
        free(entry->exp);
        destroy_type_identifier(entry->return_type);
        free(entry->return_type);
        break;
      case SEQ_TYPE_ID:
        new->function_call.type_args[type_arg_c++] = *entry->type_id;
        free(entry->type_id);
        break;
      default:
        break;
    }
    if(j > 0) remove_entry(seq, i);
    i = next_entry(seq, i);
  }
  hash_expression(new);
  seq->entries[entry_index] = (sequence_entry_t){.type = SEQ_EXPRESSION, .exp = new, .return_type = return_type};
}

void construct_type_call(sequence_t* seq, type_declaration_t* type, int type_id, int entry_index){
  type_identifier_t* new = malloc(sizeof(type_identifier_t));
  init_type_identifier_call(new, type_id, type->match_pattern.exp_count, type->match_pattern.type_count);

  int i = entry_index;
  int arg_c = 0, type_arg_c = 0;
  for(int j = 0; j < type->match_pattern.entry_count; j++){
    sequence_entry_t* entry = seq->entries + i;
    switch(entry->type){
      case SEQ_EXPRESSION:
        new->exp_args[arg_c++] = *entry->exp;
        free(entry->exp);
        free(entry->return_type);
        break;
      case SEQ_TYPE_ID:
        new->type_args[type_arg_c++] = *entry->type_id;
        free(entry->type_id);
        break;
      default:
        break;
    }
    if(j > 0) remove_entry(seq, i);
    i = next_entry(seq, i);
  }
  hash_type_identifier(new);
  seq->entries[entry_index] = (sequence_entry_t){.type = SEQ_TYPE_ID, .type_id = new};
}

void construct_variable_read(sequence_t* seq, variable_declaration_t* var, int var_id, int entry_index){
  expression_t* new = malloc(sizeof(expression_t));
  init_expression_var_read(new, var_id);

  type_identifier_t* return_type = malloc(sizeof(type_identifier_t));
  copy_type_identifier(return_type, &var->type);

  seq->entries[entry_index] = (sequence_entry_t){.type = SEQ_EXPRESSION, .exp = new, .return_type = return_type};
}

void construct_match(sequence_t* seq, trie_match_result_t* match, int entry_index){
  switch(match->type){
    case MATCH_FUNCTION:
      construct_fn_call(seq, &match->fndec, match->index, entry_index);
      break;
    case MATCH_TYPE:
      construct_type_call(seq, &match->typedec, match->index, entry_index);
      break;
    case MATCH_VARIABLE:
      construct_variable_read(seq, &match->vardec, match->index, entry_index);
      break;
  }
}

void print_sequence_entry(sequence_entry_t* entry, context_t* context){
  switch(entry->type){
    case SEQ_EMPTY:
      //printf(RED "(%i)" RESET_COLOR, entry->empty_jump);
      break;
    case SEQ_EXPRESSION:
      print_expression(entry->exp, context);

      //printf(" -> ");
      //print_type_identifier(entry->return_type, context);
      break;
    case SEQ_IDENTIFIER:
      printf(BLACK "\"%s\"" RESET_COLOR, symbol_table_lookup(&context->symbols, entry->identifier));
      break;
    case SEQ_TYPE_ID:
      print_type_identifier(entry->type_id, context);
      break;
  }
}

void print_sequence(sequence_t* seq, context_t* context){
  for(int i = 0; i < seq->array_size; i++){
    print_sequence_entry(seq->entries + i, context);
    printf(" ");
  }
}

expression_t sequence_entry_take_exp(sequence_entry_t* entry){
  expression_t result = *entry->exp;
  free(entry->exp);
  entry->exp = NULL;
  return result;
}

type_identifier_t sequence_entry_take_return_type(sequence_entry_t* entry){
  type_identifier_t result = *entry->return_type;
  free(entry->return_type);
  entry->return_type = NULL;
  return result;
}

type_identifier_t sequence_entry_take_type_id(sequence_entry_t* entry){
  type_identifier_t result = *entry->type_id;
  free(entry->type_id);
  entry->type_id = NULL;
  return result;
}
