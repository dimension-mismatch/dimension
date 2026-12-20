#include <pattern_matching/pattern_sequence_collapse.h>

#include <stdlib.h>
#include <utils/initialization.h>
#include <utils/duplication.h>
//TODO: Do we need pattern function calls? (probably not)

// void construct_fn_call(p_sequence_t* seq, function_definition_t* fn, int fn_id, int entry_index){
//   expression_t* new = malloc(sizeof(expression_t));
//   type_identifier_t* return_type = malloc(sizeof(type_identifier_t));
//   init_expression_fn_call(new, fn_id, fn->match.exp_count, fn->match.type_count);
//   copy_type_identifier(return_type, &fn->return_type);

//   int i = entry_index;
//   int arg_c = 0, type_arg_c = 0;
//   for(int j = 0; j < fn->match.entry_count; j++){
//     p_sequence_entry_t* entry = seq->entries + i;
//     switch(entry->type){
//       case PSEQ_EXPRESSION:
//         new->function_call.exp_args[arg_c++] = *entry->exp;
//         free(entry->base_value);
//         free(entry->return_type);
//         break;
//       case PSEQ_TYPE_ID:
//         new->function_call.type_args[type_arg_c++] = *entry->type_id;
//         free(entry->type_id);
//         break;
//       default:
//         break;
//     }
//     if(j > 0) remove_entry(seq, i);
//     i = next_entry(seq, i);
//   }

//   seq->entries[entry_index] = (sequence_entry_t){.type = PSEQ_EXPRESSION, .exp = new, .return_type = return_type};
// }

void p_construct_type_call(p_sequence_t* seq, type_declaration_t* type, int type_id, int entry_index){
  pattern_type_t* new = malloc(sizeof(pattern_type_t));
  type_identifier_t* resolution = malloc(sizeof(type_identifier_t));
  int ec = type->match_pattern.exp_count, tc = type->match_pattern.type_count;
  init_pattern_type_call(new, type_id, ec, tc);
  init_type_identifier_call(resolution, type_id, ec, tc);

  int i = entry_index;
  int arg_c = 0, type_arg_c = 0;
  for(int j = 0; j < type->match_pattern.entry_count; j++){
    p_sequence_entry_t* entry = seq->entries + i;
    switch(entry->type){
      case PSEQ_EXPRESSION:
        copy_expression(resolution->exp_args + arg_c, entry->base_value);
        new->exp_args[arg_c++] = (pattern_value_t){
          .is_param = false,
          .base_value = *entry->base_value
        };

        
      
        free(entry->base_value);
        free(entry->return_type);
        break;
      case PSEQ_PARAMETER:
        resolution->exp_args[arg_c] = *entry->var_read;
        new->exp_args[arg_c++] = (pattern_value_t){
          .is_param = true,
          .param = {.constant_lvl = entry->const_lvl, .type = *entry->var_type}
        };
       
        free(entry->var_type);
        free(entry->var_read);
        break;
      case PSEQ_TYPE_ID:
        new->type_args[type_arg_c] = *entry->type_id;
        resolution->type_args[type_arg_c++] = *entry->resolution;
        free(entry->type_id);
        free(entry->resolution);
        break;
      
      default:
        break;
    }
    if(j > 0) p_remove_entry(seq, i);
    i = p_next_entry(seq, i);
  }

  seq->entries[entry_index] = (p_sequence_entry_t){.type = PSEQ_TYPE_ID, .type_id = new, .resolution = resolution};
}

// void construct_variable_read(p_sequence_t* seq, variable_declaration_t* var, int var_id, int entry_index){
//   expression_t* new = malloc(sizeof(expression_t));
//   init_expression_var_read(new, var_id);

//   type_identifier_t* return_type = malloc(sizeof(type_identifier_t));
//   copy_type_identifier(return_type, &var->type);

//   seq->entries[entry_index] = (sequence_entry_t){.type = PSEQ_EXPRESSION, .exp = new, .return_type = return_type};
// }

void p_construct_match(p_sequence_t* seq, trie_match_result_t* match, int entry_index){
  switch(match->type){
    case MATCH_FUNCTION:
      //construct_fn_call(seq, &match->fndec, match->index, entry_index);
      break;
    case MATCH_TYPE:
      p_construct_type_call(seq, &match->typedec, match->index, entry_index);
      break;
    case MATCH_VARIABLE:
      //construct_variable_read(seq, &match->vardec, match->index, entry_index);
      break;
  }
}

bool p_sequence_reduction_pass(pattern_trie_t* trie,p_sequence_t* seq){
  pattern_trie_node_t* match_progress[seq->entry_count];
  int matches[seq->entry_count];
  int positions[seq->entry_count];
  int indices[seq->entry_count];
  int match_count = 0;

  int seq_i = 0;
  for(int i = 0; i < seq->entry_count; i++){
    p_sequence_entry_t* entry = seq->entries + seq_i;
    match_progress[i] = trie->root;
    int seq_j = 0;
    for(int j = 0; j <= i; j++){
      pattern_trie_node_t* node = match_progress[j];
      if(!node){
        seq_j = p_next_entry(seq, seq_j);
        continue;
      }
      pattern_trie_node_t* next = NULL;
      switch(entry->type){
        case PSEQ_EXPRESSION:
          next = pattern_trie_node_match_expression(node, entry->return_type, CL_SUPERCONST);
          break;
        case PSEQ_IDENTIFIER:
          next = pattern_trie_node_match_identifier(node, entry->identifier);
          break;
        case PSEQ_PARAMETER:
          next = pattern_trie_node_match_pattern_variable(node, entry->var_type);
          break;
        case PSEQ_TYPE_ID:
          next = pattern_trie_node_match_pattern_type(node, entry->type_id);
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
      seq_j = p_next_entry(seq, seq_j);
    }
    seq_i = p_next_entry(seq, seq_i);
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
  p_construct_match(seq, best, index);
  return true;
}

void collapse_p_sequence(pattern_trie_t* trie, p_sequence_t* seq, context_t* c){
  // printf("sequence: ");
  // print_p_sequence(seq, c);
  // printf("\n");
  while(p_sequence_reduction_pass(trie, seq)){
    // printf("sequence: ");
    // print_p_sequence(seq, c);
    // printf("\n");
  }; 
}