#include <pattern_matching/sequence_collapse.h>

#include <stdbool.h>
#include <stdlib.h>
#include <pattern_matching/pattern_trie.h>
#include <pattern_matching/sequence.h>

#include <utils/destruction.h>
#include <utils/initialization.h>
#include <utils/duplication.h>

#include <hash_table/construct_hashing.h>

#include <comparison/comparison.h>



void construct_fn_call(sequence_t* seq, function_definition_t* fn, int fn_id, int entry_index, variable_table_t* vt){
  expression_t* new = malloc(sizeof(expression_t));
  type_identifier_t* return_type = malloc(sizeof(type_identifier_t));
  init_expression_fn_call(new, fn_id, fn->match.exp_count, fn->match.type_count);
  copy_type_identifier(return_type, &fn->return_type);

  int i = entry_index;
  int arg_c = 0, type_arg_c = 0;
  for(int j = 0; j < fn->match.entry_count; j++){
    sequence_entry_t* entry = seq->entries + i;
    pattern_entry_t* pentry = fn->match.entries + j;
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
      case SEQ_IDENTIFIER: {
        if(pentry->type != PATTERN_VARIABLE) break;
        variable_lookup_t* l = variable_table_lookup(vt, entry->identifier);
        if(!l) break; //Shouldn't ever happen
        if(pattern_type_is_field(&pentry->variable.type)){
          if(l->active_field_count > 0){
            expression_t* field = new->function_call.exp_args + arg_c++;
            init_expression_field(field, entry->identifier);
            break;
          }
        }
        if(l->is_active_var){
          expression_t* var_read = new->function_call.exp_args + arg_c++;
          init_expression_var_read(var_read, l->active_var_id);
          break;
        }
        break;
      }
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
        destroy_type_identifier(entry->return_type);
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

void construct_match(sequence_t* seq, trie_match_result_t* match, int entry_index, variable_table_t* vt){
  switch(match->type){
    case MATCH_FUNCTION:
      construct_fn_call(seq, &match->fndec, match->index, entry_index, vt);
      break;
    case MATCH_TYPE:
      construct_type_call(seq, &match->typedec, match->index, entry_index);
      break;
    // case MATCH_VARIABLE:
    //   construct_variable_read(seq, &match->vardec, match->index, entry_index);
    //   break;
  }
}

bool sequence_reduction_pass(pattern_trie_t* trie, sequence_t* seq, variable_table_t* vt){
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
          next = pattern_trie_node_match_identifier(node, entry->identifier, vt);
          break;
        case SEQ_TYPE_ID:
          next = pattern_trie_node_match_type_identifier(node, entry->type_id);
          break;
        case SEQ_FORCE_EXP_END:
          next = NULL;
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

  // printf("             ");
  // for(int i = 0; i < seq->entry_count; i++) printf("[%i]", i);
  // printf("\n");
  // for(int i = 0; i < match_count; i++){
  //   printf("match #%i %i/%i:", matches[i], positions[i], indices[i]);
  //   trie_match_result_t* match = trie->matches + matches[i];

  //   for(int x = 0; x < positions[i]; x++) printf("   ");
  //   for(int x = 0; x < match->length; x++) printf("[%c]", positions[i] == start_pos ? 'X' : '_');
  //   printf("\n");
  // }
  construct_match(seq, best, index, vt);
  return true;
}

void collapse_sequence(pattern_trie_t* trie, sequence_t* seq, variable_table_t* vt){
  // printf("sequence: ");
  // print_sequence(seq, c);
  // printf("\n");
  while(sequence_reduction_pass(trie, seq, vt)){
    // printf("sequence: ");
    // print_sequence(seq, c);
    // printf("\n");
  }; 
  for(int i = 0; i < seq->array_size; i++){
    if(seq->entries[i].type == SEQ_FORCE_EXP_END){
      remove_entry(seq, i);
    }
  }
}