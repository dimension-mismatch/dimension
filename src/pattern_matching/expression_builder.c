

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




void collapse_exp_array(pattern_trie_t* trie, sequence_t* seq){
  // printf(RED BOLD "\n Expression Array: \n" RESET_COLOR);
  // print_sequence(seq);
  // printf("\n");
  
  // while(true){
  //   int i = 0;

  //   expression_array_t* exp = start;
  //   while(i < seq->entry_count){
  //     exp = exp->next;
  //     if(best.content){
  //       break;
  //     }
  //     if(!exp){
  //       printf(RED BOLD "Resulting Expression Array: \n" RESET_COLOR);
  //       print_expression_array(start);
  //       printf("\n");
  //       *best_attempt = attempt;
  //       return start;
  //     }
    
  //     trie_match_result_t* contender = match_expression_array(trie, exp->prev, &attempt);
  //     if(contender && (!best.content || contender->priority > best.content->priority)){
  //       match_t new = {.content = contender, .location = exp->prev};
  //       best = new;
  //     }
  //     i = next_entry(seq, i);
  //   }
  //   construct_match(best);
  // }
  // return NULL;

}


void build_expression(sequence_t* sequence, pattern_trie_t* fn_trie, expression_t* result, type_identifier_t* return_type){
  init_expression_int(result, 67);
  init_type_identifier_raw_bits(return_type, 8);
}

void build_type_id(sequence_t* sequence, pattern_trie_t* type_trie, type_identifier_t* result){
  if(sequence->entry_count == 1){
    sequence_entry_t* entry = sequence->entries;
    if(entry->type == SEQ_EXPRESSION){
      expression_t* exp = entry->exp;
      if(exp->type == EXP_VALUE_LITERAL && exp->value_literal.type == VAL_UNSIGNED){
        result->type = TYPE_ID_RAW_BITS;
        result->size = *exp;
        hash_type_identifier(result);
        free(exp);
        destroy_type_identifier(entry->return_type);
        free(entry->return_type);
        return;
      }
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
        free(exp);
        destroy_pattern_type(entry->return_type);
        free(entry->return_type);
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

