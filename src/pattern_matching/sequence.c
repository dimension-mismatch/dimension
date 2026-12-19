#include <pattern_matching/sequence.h>
#include <constructs.h>
#include <pattern_matching/pattern_trie.h>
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
    case SEQ_FORCE_EXP_END:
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

void init_sequence_gap_entry(sequence_entry_t* entry){
  entry->type = SEQ_FORCE_EXP_END;
}

sequence_entry_t* push_entry(sequence_t* sequence){
  sequence->entry_count++;
  sequence->entries = realloc(sequence->entries, ++sequence->array_size * sizeof(sequence_entry_t));
  return sequence->entries + sequence->array_size - 1;
}


//Can only be used to remove the last entry if it was not initialized
void pop_entry(sequence_t* sequence){
  sequence->entry_count--;
  sequence->entries = realloc(sequence->entries, --sequence->array_size * sizeof(sequence_entry_t));
}

int next_entry(sequence_t* sequence, int i){
  i++;
  if(i < sequence->array_size && sequence->entries[i].type == SEQ_EMPTY){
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

void print_sequence_entry(sequence_entry_t* entry, context_t* context){
  switch(entry->type){
    case SEQ_EMPTY:
      printf(RED "(%i)" RESET_COLOR, entry->empty_jump);
      break;
    case SEQ_EXPRESSION:
      print_expression(entry->exp, context);

      //printf(" -> ");
      //print_type_identifier(entry->return_type, context);
      break;
    case SEQ_IDENTIFIER:
      printf(BLACK "\"%s\"" RESET_COLOR, symbol_table_lookup(&context->symbols, entry->identifier));
      break;
    case SEQ_FORCE_EXP_END:
      printf(GREEN BOLD "," RESET_COLOR);
      break;
    case SEQ_TYPE_ID:
      print_type_identifier(entry->type_id, context);
      break;
  }
}

void print_sequence(sequence_t* seq, context_t* context){
  for(int i = 0; i < seq->array_size; i++){
    print_sequence_entry(seq->entries + i, context);
    printf(", ");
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
