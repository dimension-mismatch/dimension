#include <pattern_matching/pattern_trie.h>
#include <hash_table/hash_table.h>
#include <hash_table/construct_hashing.h>
#include <comparison/comparison.h>
#include <comparison/match.h>
#include <context.h>

#include <constructs.h>

#include <utils/destruction.h>
#include <utils/duplication.h>
#include <utils/initialization.h>


#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void trie_node_init(pattern_trie_node_t* node){
  *node = (pattern_trie_node_t){
    .pattern = {.type = PATTERN_IDENTIFIER, .identifier = 0},
    .children_count = 0,
    .match_index = NO_MATCH,
    .lookup_count = 0
  };
  init_hash_table(&node->next_identifiers);
  init_hash_table(&node->next_parameters);
  init_hash_table(&node->next_pattern_types);
}

void pattern_trie_init(pattern_trie_t* trie){
  trie->match_count = 0;
  trie->matches = NULL;
  trie->scope_levels = 0;
  trie->scopes = NULL;
  trie->root = malloc(sizeof(pattern_trie_node_t));
  trie_node_init(trie->root);
}

int push_new_type_lookup(pattern_trie_node_t* node){
  node->lookup_count++;
  node->lookups = realloc(node->lookups, node->lookup_count * sizeof(type_lookup_t));
  type_lookup_t* lookup = node->lookups + node->lookup_count - 1;
  *lookup = (type_lookup_t){.count = 0, .match_ids = NULL};
  return node->lookup_count - 1;
}

void push_match_to_lookup(type_lookup_t* lookup, int match){
  lookup->count++;
  lookup->match_ids = realloc(lookup->match_ids, lookup->count * sizeof(int));
  lookup->match_ids[lookup->count - 1] = match;
}

pattern_trie_node_t* lookup_node(pattern_trie_node_t* node, type_lookup_t* lookup, int i){
  return node->children[lookup->match_ids[i]];
}

pattern_trie_node_t* pattern_trie_node_match_identifier(pattern_trie_node_t* node, int identifier, variable_table_t* vt){
  uint64_t* child_index = get_value_from_int(&node->next_identifiers, identifier);
  if(child_index) return node->children[*child_index];
  if(!vt) return NULL;
  variable_lookup_t* var = variable_table_lookup(vt, identifier);
  if(!var) return NULL;
  if(var->is_active_var){
    variable_declaration_t* vardec = vt->matches[var->active_var_id].vardec;
    pattern_trie_node_t* var_match = pattern_trie_node_match_expression(node, &vardec->type, vardec->constant_lvl);
    if(var_match) return var_match;
  } 
  if(var->active_field_count > 0){
    type_identifier_t field;
    init_type_identifier_to_field(&field);
    pattern_trie_node_t* field_match = pattern_trie_node_match_expression(node, &field, CL_SUPERCONST);
    
    destroy_type_identifier(&field); //not needed bc field type doesn't allocate anything
    if(field_match) return field_match;
  }
  return NULL;
}

pattern_trie_node_t* pattern_trie_node_match_type_identifier(pattern_trie_node_t* node, type_identifier_t* typeid){
  uint64_t* lid = get_value_from_hash(&node->next_parameters, type_unique_ish_id(typeid));
  if(!lid) return NULL;
  type_lookup_t* lookup = node->lookups + *lid;
  for(int i = 0; i < lookup->count; i++){
    pattern_trie_node_t* candidate = lookup_node(node, lookup, i);
    //We know this entry matches a pattern type because it shows up in the lookup's match ids
    pattern_type_t* compare = &candidate->pattern.pattern_type;
    if(test_pattern_type(compare, typeid)){
      //TODO: return best match rather than the first (specificity)
      return candidate;
    }
  }
  return NULL;
}

pattern_trie_node_t* pattern_trie_node_match_expression(pattern_trie_node_t* node, type_identifier_t* return_type, const_lvl_t const_lvl){
  uint64_t* lid = get_value_from_hash(&node->next_parameters, type_unique_ish_id(return_type));
  if(!lid) return NULL;
  type_lookup_t* lookup = node->lookups + *lid;

  for(int i = 0; i < lookup->count; i++){
    pattern_trie_node_t* candidate = lookup_node(node, lookup, i);
    //We know this entry matches a parameter because it shows up in the lookup's match ids
    pattern_variable_t* compare = &candidate->pattern.variable;
    if(test_pattern_variable(compare, return_type, const_lvl)){
      //TODO: return best match rather than the first (specificity)
      return candidate;
    }
  }
  return NULL;
}

pattern_trie_node_t* pattern_trie_node_match_pattern_type(pattern_trie_node_t* node, pattern_type_t* ptype){
  uint64_t* lid = get_value_from_hash(&node->next_pattern_types, pattern_type_unique_ish_id(ptype));
  if(!lid) return NULL;
  type_lookup_t* lookup = node->lookups + *lid;
  for(int i = 0; i < lookup->count; i++){
    pattern_trie_node_t* candidate = lookup_node(node, lookup, i);
    //We know this entry matches a pattern type because it shows up in the lookup's match ids
    pattern_type_t* compare = &candidate->pattern.pattern_type;
    if(pattern_type_compare(compare, ptype)){
      return candidate;
    }
  }
  return NULL;
}

pattern_trie_node_t* pattern_trie_node_match_pattern_variable(pattern_trie_node_t* node, pattern_type_t* var_type){
  uint64_t* lid = get_value_from_hash(&node->next_parameters, pattern_type_unique_ish_id(var_type));
  if(!lid) return NULL;
  type_lookup_t* lookup = node->lookups + *lid;
  for(int i = 0; i < lookup->count; i++){
    pattern_trie_node_t* candidate = lookup_node(node, lookup, i);
    //We know this entry matches a variable because it shows up in the lookup's match ids
    pattern_variable_t* compare = &candidate->pattern.variable;
    if(pattern_type_compare(&compare->type, var_type)){
      return candidate;
    }
  }
  return NULL;
}

pattern_trie_node_t* pattern_trie_node_match_pattern_value(pattern_trie_node_t* node, pattern_value_t* pval, pattern_type_t* return_type){
  if(pval->is_param){
    return pattern_trie_node_match_pattern_variable(node, &pval->param.type);
  }
  else{
    return pattern_trie_node_match_pattern_type(node, return_type);
  }
  
}

pattern_trie_node_t* pattern_trie_node_find_next(pattern_trie_node_t* node, pattern_entry_t* entry){
  switch(entry->type){
    case PATTERN_IDENTIFIER:
      return pattern_trie_node_match_identifier(node, entry->identifier, NULL);
    case PATTERN_VARIABLE:
      return pattern_trie_node_match_pattern_variable(node, &entry->variable.type);
    case PATTERN_TYPE: 
      return pattern_trie_node_match_pattern_type(node, &entry->pattern_type);
  }
}

pattern_trie_node_t* pattern_trie_node_match_pattern(pattern_trie_node_t* node, pattern_t* pattern, int* entry_index){
  while(*entry_index < pattern->entry_count){
    pattern_entry_t* entry = pattern->entries + *entry_index;
    pattern_trie_node_t* next = pattern_trie_node_find_next(node, entry);
    if(!next){
      return node;
    }
    node = next;
    (*entry_index)++;
  }
  return node;
}

trie_match_result_t* pattern_trie_validate_pattern(pattern_trie_t* trie, pattern_t* pattern){
  int entry_index = 0;
  pattern_trie_node_t* node = pattern_trie_node_match_pattern(trie->root, pattern, &entry_index);
  if(entry_index < pattern->entry_count){
    return NULL;
  }
  if(node->match_index == NO_MATCH){
    return NULL;
  }
  return trie->matches + node->match_index;
}

pattern_trie_node_t* pattern_trie_node_add_child(pattern_trie_node_t* node){
  node->children_count++;
  node->children = realloc(node->children, node->children_count * sizeof(pattern_trie_node_t*));
  pattern_trie_node_t* new_node = malloc(sizeof(pattern_trie_node_t));
  node->children[node->children_count - 1] = new_node;
  trie_node_init(new_node);
  new_node->parent = node;
  return new_node;
}

void pattern_trie_add_match_result(pattern_trie_t* trie, trie_match_result_t* match, pattern_trie_node_t* node){
  trie->match_count++;
  trie->matches = realloc(trie->matches, trie->match_count * sizeof(trie_match_result_t));
  trie_match_result_t* mp = trie->matches + trie->match_count - 1;
  *mp = *match;
  mp->match = node;
}

void pattern_trie_push_pattern(pattern_trie_t* trie, pattern_t* pattern, trie_match_result_t* match){
  int entry_index = 0;
  pattern_trie_node_t* node = pattern_trie_node_match_pattern(trie->root, pattern, &entry_index);

  while(entry_index < pattern->entry_count){
    pattern_entry_t* entry = pattern->entries + entry_index;
    switch(entry->type){
      case PATTERN_IDENTIFIER:
        hash_int_value(&node->next_identifiers, entry->identifier, node->children_count);
        break;
      case PATTERN_VARIABLE: {
        hash_t uiid = pattern_type_unique_ish_id(&entry->variable.type);
        uint64_t *mip = get_value_from_hash(&node->next_parameters, uiid);
        int match_index;
        if(!mip){ 
          match_index = push_new_type_lookup(node);
          hash_hash_value(&node->next_parameters, uiid, match_index);
        }
        else{
          match_index = *mip;
        }
        push_match_to_lookup(node->lookups + match_index, node->children_count);
        break;
      }
      case PATTERN_TYPE: {
        hash_t uiid = pattern_type_unique_ish_id(&entry->pattern_type);
        uint64_t *mip = get_value_from_hash(&node->next_pattern_types, uiid);
        int match_index;
        if(!mip){ 
          match_index = push_new_type_lookup(node);
          hash_hash_value(&node->next_pattern_types, uiid, match_index);
        }
        else{
          match_index = *mip;
        }
        push_match_to_lookup(node->lookups + match_index, node->children_count);
        break;
      }
    }
    pattern_trie_node_t* child = pattern_trie_node_add_child(node);
    copy_pattern_entry(&child->pattern, pattern->entries + entry_index);
    node = child;
    entry_index++;
  }
  node->match_index = trie->match_count;
  pattern_trie_add_match_result(trie, match, node);
}




void pattern_trie_push_type(pattern_trie_t *trie, type_declaration_t *type){
  trie_match_result_t new = {.type = MATCH_TYPE, .priority = 0, .typedec = *type, .length = type->match_pattern.entry_count, .index = trie->match_count};
  pattern_trie_push_pattern(trie, &type->match_pattern, &new);
}

void pattern_trie_push_function(pattern_trie_t* trie, function_definition_t* fn){
  trie_match_result_t new = {.type = MATCH_FUNCTION, .priority = fn->priority, .fndec = *fn, .length = fn->match.entry_count, .index = trie->match_count};
  pattern_trie_push_pattern(trie, &fn->match, &new);
}

void destroy_type_lookup(type_lookup_t* lookup){
  free(lookup->match_ids);
  lookup->match_ids = NULL;
  lookup->count = 0;
}

void destroy_pattern_trie_node(pattern_trie_node_t* node){
  DESTROY_ARRAY(node, lookup_count, lookups, type_lookup)

  destroy_pattern_entry(&node->pattern);
  destroy_int_hash_table(&node->next_identifiers);
  destroy_int_hash_table(&node->next_parameters);
  destroy_int_hash_table(&node->next_pattern_types);
  for(int i = 0; i < node->children_count; i++){
    destroy_pattern_trie_node(node->children[i]);
    free(node->children[i]);
  }
  node->children_count = 0;
  free(node->children);
  node->children = NULL;

 
}

void destroy_trie_match_result(trie_match_result_t* result){
  switch(result->type){
    case MATCH_FUNCTION:
      destroy_function_definition(&result->fndec);
    break;
    case MATCH_TYPE:
      destroy_type_declaration(&result->typedec);
    break;
  }
}
void destroy_pattern_trie(pattern_trie_t* trie){
  destroy_pattern_trie_node(trie->root);
  free(trie->root);
  for(int i = 0; i < trie->match_count; i++){
    destroy_trie_match_result(trie->matches + i);
  }
  free(trie->matches);
  free(trie->scopes);
  trie->scopes = NULL;
  trie->matches = NULL;
  trie->match_count = 0;
  trie->scope_levels = 0;
}


void pattern_trie_scope_in(pattern_trie_t *trie){
  trie->scope_levels++;
  trie->scopes = realloc(trie->scopes, trie->scope_levels * sizeof(int));
  trie->scopes[trie->scope_levels - 1] = trie->match_count;
}

int pattern_trie_current_scope(pattern_trie_t* trie){
  return trie->scopes[trie->scope_levels - 1];
}

int lookup_pop_pattern(pattern_trie_node_t* node, int lookup_id, pattern_entry_t* entry){
  type_lookup_t* lookup = node->lookups + lookup_id;
  for(int i = 0; i < lookup->count; i++){
    pattern_entry_t* compareto = &node->children[lookup->match_ids[i]]->pattern;
    if(pattern_entry_compare(compareto, entry)){
      int child_index = lookup->match_ids[i];
      if(i == 0){
        if(entry->type == PATTERN_TYPE){
          remove_hash_value(&node->next_pattern_types, pattern_type_unique_ish_id(&entry->pattern_type));
        }
        else{
          remove_hash_value(&node->next_parameters, pattern_type_unique_ish_id(&entry->variable.type));
        }
        free(lookup->match_ids);
        lookup->count = 0;
        node->lookup_count = lookup_id;
        node->lookups = realloc(node->lookups, node->lookup_count * sizeof(type_lookup_t));
      }
      else{
        lookup->count = i;
        lookup->match_ids = realloc(lookup->match_ids, lookup->count * sizeof(int));
      }
      return child_index;
    }
  }
  return 0;
}

void pattern_trie_pop_pattern(pattern_trie_t* trie, int match_to_remove){
  pattern_trie_node_t* node = (trie->matches + match_to_remove)->match;
  if(node->children_count > 0){
    return;
  }

  pattern_entry_t* slice_pattern;
  while(node->children_count < 2 && node->parent){
    pattern_trie_node_t* next = node->parent;
    slice_pattern = &node->pattern;
    if(next){
      node = next;
    }
    else{
      break;
    }
  }
  
  int child_index = 0;
  switch(slice_pattern->type){
    case PATTERN_IDENTIFIER:  
      child_index = *get_value_from_int(&node->next_identifiers, slice_pattern->identifier);
      remove_int_value(&node->next_identifiers, slice_pattern->identifier);
      
      break;
    case PATTERN_VARIABLE: {
      hash_t uiid = pattern_type_unique_ish_id(&slice_pattern->variable.type);
      uint64_t *mip = get_value_from_hash(&node->next_parameters, uiid);
      int match_index = mip? *mip : 0;
      child_index = lookup_pop_pattern(node, match_index, slice_pattern);
      break;
    }
    case PATTERN_TYPE: {
      hash_t uiid = pattern_type_unique_ish_id(&slice_pattern->pattern_type);
      uint64_t *mip = get_value_from_hash(&node->next_pattern_types, uiid);
      int match_index = mip? *mip : 0;
      child_index = lookup_pop_pattern(node, match_index, slice_pattern);
      break;
    }
  }

  destroy_pattern_trie_node(node->children[child_index]);
  free(node->children[child_index]);
  
  node->children_count = child_index;
  node->children = realloc(node->children, node->children_count * sizeof(pattern_trie_node_t*));

  destroy_trie_match_result(trie->matches + match_to_remove);
}
void pattern_trie_scope_out(pattern_trie_t* trie){
  for(int i = trie->match_count - 1; i >= trie->scopes[trie->scope_levels - 1]; i--){
    pattern_trie_pop_pattern(trie, i);
  }
  trie->match_count = trie->scopes[trie->scope_levels - 1];
  trie->matches = realloc(trie->matches, trie->match_count * sizeof(trie_match_result_t));
  trie->scope_levels--;
  trie->scopes = realloc(trie->scopes, trie->scope_levels * sizeof(int));
}