#include <pattern_matching/pattern_sequence.h>
#include <constructs.h>
#include <hash_table/pattern_trie.h>
#include <colors.h>
#include <utils/initialization.h>

#include <utils/printing.h>

#include <stdlib.h>

void p_sequence_init(p_sequence_t* sequence){
  sequence->entries = NULL;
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
  entry->return_type = malloc(sizeof(pattern_type_t));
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
  sequence->entries = realloc(sequence->entries, ++sequence->entry_count * sizeof(p_sequence_entry_t));
  return sequence->entries + sequence->entry_count - 1;
}

int p_next_entry(p_sequence_t* sequence, int i){
  i++;
  if(sequence->entries[i].type == PSEQ_EMPTY){
    return i + sequence->entries[i].empty_jump;
  }
  return i;
}

void p_remove_entry(p_sequence_t* seq, int i){
  int span = 1;
  p_sequence_entry_t* entry = seq->entries + i;
  p_sequence_entry_t* start = entry, *end = entry;
  if(i < seq->entry_count - 1){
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

void p_replace_match(p_sequence_t* seq, int match_index, int match_length, p_sequence_entry_t entry){
  seq->entries[match_index] = entry;
  int i = p_next_entry(seq, match_index);
  for(int j = 0; j < match_length - 1; j++){
    int next = p_next_entry(seq, i);
    p_remove_entry(seq, i);
    i = next;
  }
}


trie_match_result_t* p_match_sequence(pattern_trie_t* trie, p_sequence_t* sequence){
  pattern_trie_node_t* node = trie->root;
  for(int i = 0; i < sequence->entry_count; i = p_next_entry(sequence, i)){
    p_sequence_entry_t* entry = sequence->entries + i;
    pattern_trie_node_t* next_node = NULL;
    switch(entry->type){
      case PSEQ_IDENTIFIER:
        next_node = pattern_trie_node_match_identifier(node, entry->identifier);
        break;
      case PSEQ_PARAMETER:
        //TODO: match const lvl?
        next_node = pattern_trie_node_match_pattern_variable(node, entry->var_type);
      case PSEQ_EXPRESSION:
        next_node = pattern_trie_node_match_pattern_variable(node, entry->return_type);
        break;
      case PSEQ_TYPE_ID:
        next_node = pattern_trie_node_match_pattern_type(node, entry->type_id);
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

//   seq->entries[entry_index] = (sequence_entry_t){.type = SEQ_EXPRESSION, .exp = new, .return_type = return_type};
// }

void p_construct_type_call(p_sequence_t* seq, type_declaration_t* type, int type_id, int entry_index){
  pattern_type_t* new = malloc(sizeof(pattern_type_t));
  init_pattern_type_call(new, type_id, type->match_pattern.exp_count, type->match_pattern.type_count);

  int i = entry_index;
  int arg_c = 0, type_arg_c = 0;
  for(int j = 0; j < type->match_pattern.entry_count; j++){
    p_sequence_entry_t* entry = seq->entries + i;
    switch(entry->type){
      case PSEQ_EXPRESSION:
        new->exp_args[arg_c++] = (pattern_value_t){
          .is_param = false,
          .base_value = *entry->base_value
        };
      
        free(entry->base_value);
        free(entry->return_type);
        break;
      case PSEQ_PARAMETER:
        new->exp_args[arg_c++] = (pattern_value_t){
          .is_param = true,
          .param = {.constant_lvl = entry->const_lvl, .type = *entry->var_type}
        };
        free(entry->return_type);
      case PSEQ_TYPE_ID:
        new->type_args[type_arg_c++] = *entry->type_id;
        free(entry->type_id);
        break;
      
      default:
        break;
    }
    if(j > 0) p_remove_entry(seq, i);
    i = p_next_entry(seq, i);
  }

  seq->entries[entry_index] = (p_sequence_entry_t){.type = PSEQ_TYPE_ID, .type_id = new};
}

// void construct_variable_read(p_sequence_t* seq, variable_declaration_t* var, int var_id, int entry_index){
//   expression_t* new = malloc(sizeof(expression_t));
//   init_expression_var_read(new, var_id);

//   type_identifier_t* return_type = malloc(sizeof(type_identifier_t));
//   copy_type_identifier(return_type, &var->type);

//   seq->entries[entry_index] = (sequence_entry_t){.type = SEQ_EXPRESSION, .exp = new, .return_type = return_type};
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

void print_p_sequence_entry(p_sequence_entry_t* entry, context_t* context){
  switch(entry->type){
    case PSEQ_EMPTY:
      printf(RED "(%i)" RESET_COLOR, entry->empty_jump);
      break;
    case PSEQ_EXPRESSION:
      print_expression(entry->base_value, context);

      printf(" -> ");
      print_pattern_type(entry->return_type, context);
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
  for(int i = 0; i < seq->entry_count; i++){
    print_p_sequence_entry(seq->entries + i, context);
    printf(" ");
  }
}