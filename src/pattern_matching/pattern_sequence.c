#include <pattern_matching/pattern_sequence.h>
#include <constructs.h>
#include <pattern_matching/pattern_trie.h>
#include <colors.h>
#include <utils/initialization.h>

#include <utils/printing.h>

#include <stdlib.h>

void p_sequence_init(p_sequence_t* sequence){
  sequence->entries = NULL;
  sequence->array_size = 0;
  sequence->entry_count = 0;
}

void p_sequence_destroy(p_sequence_t* sequence){
  //Maybe we also should destroy the entries themselves
  free(sequence->entries);
  sequence->entries = NULL;
}

void init_p_sequence_parameter_entry(p_sequence_entry_t* entry){
  entry->type = PSEQ_PARAMETER;
  entry->var_type = malloc(sizeof(pattern_type_t));
}
void init_p_sequence_expression_entry(p_sequence_entry_t* entry){
  entry->type = PSEQ_EXPRESSION;
  entry->return_type = malloc(sizeof(type_identifier_t));
  entry->base_value = malloc(sizeof(expression_t));
}

void init_p_sequence_type_identifier_entry(p_sequence_entry_t* entry){
  entry->type = PSEQ_TYPE_ID;
  entry->type_id = malloc(sizeof(pattern_type_t));
  entry->resolution = malloc(sizeof(type_identifier_t));
}

void init_p_sequence_identifier_entry(p_sequence_entry_t* entry){
  entry->type = PSEQ_IDENTIFIER;
}

p_sequence_entry_t* p_push_entry(p_sequence_t* sequence){
  sequence->entry_count++;
  sequence->entries = realloc(sequence->entries, ++sequence->array_size * sizeof(p_sequence_entry_t));
  return sequence->entries + sequence->array_size - 1;
}

int p_next_entry(p_sequence_t* sequence, int i){
  i++;
  if(i < sequence->array_size && sequence->entries[i].type == PSEQ_EMPTY){
    return i + sequence->entries[i].empty_jump;
  }
  return i;
}

void p_remove_entry(p_sequence_t* seq, int i){
  seq->entry_count--;
  int span = 1;
  p_sequence_entry_t* entry = seq->entries + i;
  p_sequence_entry_t* start = entry, *end = entry;
  if(i < seq->array_size - 1){
    p_sequence_entry_t* next = entry + 1;
    if(next->type == PSEQ_EMPTY){
      end += next->empty_jump;
      span += next->empty_jump;
    }
  }
  if(i > 0){
    p_sequence_entry_t* prev = entry - 1;
    if(prev->type == PSEQ_EMPTY){
      start -= prev->empty_jump;
      span += prev->empty_jump;
    }
  }
  entry->type = PSEQ_EMPTY;
  entry->empty_jump = 0;
  start->empty_jump = span;
  end->empty_jump = span;
}


void print_p_sequence_entry(p_sequence_entry_t* entry, context_t* context){
  switch(entry->type){
    case PSEQ_EMPTY:
      printf(RED "(%i)" RESET_COLOR, entry->empty_jump);
      break;
    case PSEQ_EXPRESSION:
      print_expression(entry->base_value, context);

      printf(" -> ");
      print_type_identifier(entry->return_type, context);
      break;
    case PSEQ_PARAMETER:
      printf("(");
      for(int i = 0; i <= entry->const_lvl; i++) printf(":");
      print_pattern_type(entry->var_type, context);
      printf(")");
      break;
    case PSEQ_IDENTIFIER:
      printf(BLACK "\"%s\"" RESET_COLOR, symbol_table_lookup(&context->symbols, entry->identifier));
      break;
    case PSEQ_TYPE_ID:
      print_pattern_type(entry->type_id, context);
      break;
  }
}

void print_p_sequence(p_sequence_t* seq, context_t* context){
  for(int i = 0; i < seq->array_size; i++){
    print_p_sequence_entry(seq->entries + i, context);
    printf(" ");
  }
}

pattern_type_t p_sequence_entry_take_type_id(p_sequence_entry_t* entry){
  pattern_type_t result = *entry->type_id;
  free(entry->type_id);
  entry->type_id = NULL;
  return result;
}

type_identifier_t p_sequence_entry_take_resolution(p_sequence_entry_t* entry){
  type_identifier_t result = *entry->resolution;
  free(entry->resolution);
  entry->resolution = NULL;
  return result;
}