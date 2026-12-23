#include <pattern_matching/variable_map.h>
#include <context.h>

#include <utils/destruction.h>
#include <utils/printing.h>

#include <stdlib.h>
#include <stdio.h>
void variable_table_init(variable_table_t* vt){
  *vt = (variable_table_t){};
  init_hash_table(&vt->table);
}

void variable_lookup_destroy(variable_lookup_t* l){
  free(l->match_ids);
  l->match_ids = NULL;
  l->count = 0;
}

void variable_match_destroy(variable_match_t* m){
  if(m->is_field) return;
  destroy_variable_declaration(m->vardec);
  free(m->vardec);
}
void variable_table_destroy(variable_table_t* vt){
  for(int i = 0; i < vt->table.key_count; i++){
    variable_lookup_destroy(vt->lookups + i);
  }
  free(vt->lookups);
  for(int i = 0; i < vt->match_count; i++){
    variable_match_destroy(vt->matches + i);
  }
  free(vt->matches);
  destroy_int_hash_table(&vt->table);
  free(vt->scopes);
}


variable_lookup_t* vt_find_lookup(variable_table_t* vt, int name){
  uint64_t* lid = get_value_from_int(&vt->table, name);
  if(lid){
    return vt->lookups + *lid;
  }
  int c = vt->table.key_count;
  hash_int_value(&vt->table, name, c);
  vt->lookups = realloc(vt->lookups, vt->table.key_count * sizeof(variable_lookup_t));
  variable_lookup_t* ret = vt->lookups + c;
  ret->count = 0;
  ret->match_ids = NULL;
  ret->is_active_var = false;
  ret->active_field_count = 0;
  return ret;
}

void vt_add_lookup_entry(variable_lookup_t* l, int match_id){
  int c = l->count++;
  l->match_ids = realloc(l->match_ids, l->count * sizeof(int));
  l->match_ids[c] = match_id;
}

variable_match_t* vt_add_match(variable_table_t* vt){
  int c = vt->match_count++;
  vt->matches = realloc(vt->matches, vt->match_count * sizeof(variable_match_t));
  return vt->matches + c;
}

void variable_table_add_vardec(variable_table_t* vt, variable_declaration_t vardec){
  variable_lookup_t* l = vt_find_lookup(vt, vardec.var_name);
  l->is_active_var = true;
  l->active_var_id = vt->match_count;
  vt_add_lookup_entry(l, vt->match_count);
  variable_match_t* dst = vt_add_match(vt);
  *dst = (variable_match_t){.is_field = false, .vardec = malloc(sizeof(variable_declaration_t))};
  *dst->vardec = vardec;
}

void variable_table_add_field(variable_table_t* vt, int field_name){
  variable_lookup_t* l = vt_find_lookup(vt, field_name);
  vt_add_lookup_entry(l, vt->match_count);
  variable_match_t* dst = vt_add_match(vt);
  *dst = (variable_match_t){.is_field = true, .name = field_name};
  l->active_field_count++;
}

int variable_table_current_scope(variable_table_t* vt){
  return vt->scopes[vt->scope_depth - 1];
}

void variable_table_scope_in(variable_table_t* vt){
  int c = vt->scope_depth++;
  vt->scopes = realloc(vt->scopes, vt->scope_depth * sizeof(int));
  vt->scopes[c] = vt->match_count;
}


void variable_table_scope_out(variable_table_t* vt){
  int c = variable_table_current_scope(vt);
  for(int i = vt->match_count - 1; i >= c; i--){
    variable_match_t* match = vt->matches + i;
    int name = match->is_field ? match->name : match->vardec->var_name;
  
    uint64_t* lid = get_value_from_int(&vt->table, name);
    if(!lid) continue;
    variable_lookup_t* l = vt->lookups + *lid;
    int lc = --l->count;
    l->match_ids = realloc(l->match_ids, lc * sizeof(int));
    if(lc == 0){
      remove_int_value(&vt->table, name);
      int lc2 = vt->table.key_count;
      vt->lookups = realloc(vt->lookups, lc2 * sizeof(variable_lookup_t));
    }
    else{
      if(match->is_field){
        l->active_field_count--;
      }
      else{
        l->is_active_var = false;
        for(int i = l->count - 1; i >= 0; i--){
          if(!vt->matches[l->match_ids[i]].is_field){
            l->is_active_var = true;
            l->active_var_id = l->match_ids[i];
            break;
          }
        }
      }
    }
    variable_match_destroy(match);
  }
  vt->matches = realloc(vt->matches, c * sizeof(variable_match_t));
  vt->match_count = c;
  vt->scope_depth--;
  vt->scopes = realloc(vt->scopes, vt->scope_depth * sizeof(int));
}
variable_lookup_t* variable_table_lookup(variable_table_t* vt, int name){
  uint64_t* lid = get_value_from_int(&vt->table, name);
  if(!lid) return NULL;
  return vt->lookups + *lid;
}
variable_declaration_t* variable_table_lookup_variable(variable_table_t*vt, int name){
  variable_lookup_t* l = variable_table_lookup(vt, name);
  if(!l) return NULL;
  if(!l->is_active_var) return NULL;
  return vt->matches[l->active_var_id].vardec;
}

bool variable_table_lookup_field(variable_table_t* vt, int name){
  variable_lookup_t* l = variable_table_lookup(vt, name);
  if(!l) return false;
  return l->active_field_count > 0;
}