

#include <tokens/tokenizer.h>
#include <constructs.h>

#include <hash_table/pattern_trie.h>
#include <hash_table/construct_hashing.h>
#include <utils/initialization.h>
#include <utils/destruction.h>
#include <utils/duplication.h>

#include <pattern_matching/expression_builder.h>
#include <pattern_matching/sequence.h>
#include <pattern_matching/pattern_sequence.h>

#include <stdlib.h>


bool sequence_reduction_pass(pattern_trie_t* trie, sequence_t* seq){
  pattern_trie_node_t* match_progress[seq->entry_count];
  int matches[seq->entry_count];
  int positions[seq->entry_count];
  int indices[seq->entry_count];
  int match_count = 0;

  int seq_i = 0;
  for(int i = 0; i < seq->entry_count; i++){
    sequence_entry_t* entry = seq->entries + seq_i;
    match_progress[i] = trie->root;
    int seq_j = 0;
    for(int j = 0; j <= i; j++){
      pattern_trie_node_t* node = match_progress[j];
      if(!node){
        seq_j = next_entry(seq, seq_j);
        continue;
      }
      pattern_trie_node_t* next = NULL;
      switch(entry->type){
        case SEQ_EXPRESSION:
          next = pattern_trie_node_match_expression(node, entry->return_type, entry->exp->const_lvl);
          break;
        case SEQ_IDENTIFIER:
          next = pattern_trie_node_match_identifier(node, entry->identifier);
          break;
        case SEQ_TYPE_ID:
          next = pattern_trie_node_match_type_identifier(node, entry->type_id);
          break;
        default:
          break;
      }
      match_progress[j] = next;
      if(next && next->match_index != NO_MATCH){
        matches[match_count] = next->match_index;
        positions[match_count] = j;
        indices[match_count] = seq_j;
        match_count++;
      }
      seq_j = next_entry(seq, seq_j);
    }
    seq_i = next_entry(seq, seq_i);
  }
  if(match_count == 0) return false;

  trie_match_result_t* best = trie->matches + matches[0];
  int best_priority = best->priority;
  int start_pos = positions[0];
  int end_pos = start_pos + best->length;
  int index = indices[0];

  for(int i = 1; i < match_count; i++){
    if(i >= end_pos){
      break;
    }
    trie_match_result_t* cur = trie->matches + matches[i];
    if(cur->priority > best_priority){
      best = trie->matches + matches[0];
      best_priority = cur->priority;
      start_pos = positions[i];
      end_pos = start_pos + cur->length;
      index = indices[i];
    }
  }

  printf("             ");
  for(int i = 0; i < seq->entry_count; i++) printf("[%i]", i);
  printf("\n");
  for(int i = 0; i < match_count; i++){
    printf("match #%i %i/%i:", matches[i], positions[i], indices[i]);
    trie_match_result_t* match = trie->matches + matches[i];

    for(int x = 0; x < positions[i]; x++) printf("   ");
    for(int x = 0; x < match->length; x++) printf("[%c]", positions[i] == start_pos ? 'X' : '_');
    printf("\n");
  }
  construct_match(seq, best, index);
  return true;
}

void collapse_sequence(pattern_trie_t* trie, sequence_t* seq, context_t* c){
  printf("sequence: ");
  print_sequence(seq, c);
  printf("\n");
  while(sequence_reduction_pass(trie, seq)){
    printf("sequence: ");
    print_sequence(seq, c);
    printf("\n");
  }; 
}


void build_expression(sequence_t* sequence, pattern_trie_t* fn_trie, expression_t* result, type_identifier_t* return_type, context_t* c){
  collapse_sequence(fn_trie, sequence, c);

  
  int n = sequence->entry_count;
  sequence_entry_t* entry = sequence->entries;
  if(n == 1){
    if(entry->type == SEQ_EXPRESSION){
      *result = sequence_entry_take_exp(entry);
      *return_type = sequence_entry_take_return_type(entry);
    }
    else{
      //TODO: throw error
      init_expression_int(result, 67);
      init_type_identifier_raw_bits(return_type, 8);
    }
  }
  else{
    init_expression_vector(result, n);
    init_type_identifier_vector(return_type, n);
    int seq_i = 0;
    for(int i = 0; i < n; i++){
      entry = sequence->entries + seq_i;
      switch(entry->type){
        case SEQ_EXPRESSION:
          result->vector.components[i] = sequence_entry_take_exp(entry);
          return_type->components[i] = sequence_entry_take_return_type(entry);
          break;
        case SEQ_TYPE_ID:
        case SEQ_IDENTIFIER:
        case SEQ_EMPTY:
          init_expression_int(result, 67);
          init_type_identifier_raw_bits(return_type, 8);
          break;
      }
      seq_i = next_entry(sequence, seq_i);
    }
  }
}

void build_type_id(sequence_t* sequence, pattern_trie_t* type_trie, type_identifier_t* result, context_t* c){
  if(sequence->entry_count == 1){
    sequence_entry_t* entry = sequence->entries;
    if(entry->type == SEQ_EXPRESSION){
      expression_t* exp = entry->exp;
      if(exp->type == EXP_VALUE_LITERAL && exp->value_literal.type == VAL_UNSIGNED){
        result->type = TYPE_ID_RAW_BITS;
        result->size = sequence_entry_take_exp(entry);
        hash_type_identifier(result);
        return;
      }
    }
  }

  collapse_sequence(type_trie, sequence, c);

  if(sequence->entry_count == 1){
    sequence_entry_t* entry = sequence->entries;
    if(entry->type == SEQ_TYPE_ID){
      *result = sequence_entry_take_type_id(entry);
      return;
    }
  }
  init_type_identifier_raw_bits(result, 8);
}

void build_pattern_type(p_sequence_t* sequence, pattern_trie_t* type_trie, pattern_type_t* result, type_identifier_t* resolution){
  if(sequence->entry_count == 1){
    p_sequence_entry_t* entry = sequence->entries;
    if(entry->type == PSEQ_EXPRESSION){
      expression_t* exp = entry->base_value;
      if(exp->type == EXP_VALUE_LITERAL && exp->value_literal.type == VAL_UNSIGNED){
        result->type = TYPE_ID_RAW_BITS;
        result->size = malloc(sizeof(pattern_value_t));
        *result->size = (pattern_value_t){.is_param = false, .base_value = *exp};

        resolution->type = TYPE_ID_RAW_BITS;
        copy_expression(&resolution->size, exp);
        
        hash_pattern_type(result);
        hash_type_identifier(resolution);

        destroy_pattern_type(entry->return_type);
        free(entry->return_type);
        free(exp);
        return;
      }
    }
  }


  init_pattern_type_raw_bits(result, 17);
  init_type_identifier_raw_bits(resolution, 17);
  
}



//[i] + [f] * [f] ^ [f]
//^^^^^^^^^ 
//      ^^^^^^^^^
//            ^^^^^^^^^ 


//[i] + [f] * [f]
//^^^^^^^^^
//      ^^^^^^^^^


//[i] + [f]
//^^^^^^^^^

