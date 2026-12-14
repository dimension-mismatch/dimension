

#include <tokens/tokenizer.h>
#include <constructs.h>

#include <pattern_matching/pattern_trie.h>
#include <hash_table/construct_hashing.h>
#include <utils/initialization.h>
#include <utils/destruction.h>
#include <utils/duplication.h>

#include <pattern_matching/expression_builder.h>
#include <pattern_matching/sequence.h>
#include <pattern_matching/sequence_collapse.h>
#include <pattern_matching/pattern_sequence.h>
#include <pattern_matching/pattern_sequence_collapse.h>

#include <stdlib.h>

#include <stdio.h>


void build_expression(sequence_t* sequence, pattern_trie_t* fn_trie, expression_t* result, type_identifier_t* return_type, context_t* c){
  collapse_sequence(fn_trie, sequence, c);

  
  int n = sequence->entry_count;
  sequence_entry_t* entry = sequence->entries;
  printf("n = %i\n", n);
  print_sequence(sequence, c);
  printf("\n");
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
          init_expression_int(result->vector.components + i, 67);
          init_type_identifier_raw_bits(return_type->components + i, 8);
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

void build_pattern_type(p_sequence_t* sequence, pattern_trie_t* type_trie, pattern_type_t* result, type_identifier_t* resolution, context_t* c){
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

        destroy_type_identifier(entry->return_type);
        free(entry->return_type);
        free(exp);
        return;
      }
    }
  }

  collapse_p_sequence(type_trie, sequence, c);

  if(sequence->entry_count == 1){
    p_sequence_entry_t* entry = sequence->entries;
    if(entry->type == PSEQ_TYPE_ID){
      *result = p_sequence_entry_take_type_id(entry);
      init_type_identifier_raw_bits(resolution, 42);
      return;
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

