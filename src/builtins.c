#include <builtins.h>
#include <utils/initialization.h>
#include <utils/addition.h>

void add_basic_type(context_t* c, char* name){
  type_declaration_t type;
  init_pattern_identifier(&type.match_pattern, symbol_table_add(&c->symbols, name));
  type.is_is = true;
  type.entry.is_vector = true;
  type.entry.subvector.component_count = 0;
  type.entry.subvector.components = NULL;
  type_entry_t* entry = add_vector_component(&type.entry);
  entry->name = 0;
  entry->is_vector = false;
  init_type_identifier_raw_bits(&entry->base, 8);
  type.is_static_size = true;
  type.size = 8;
  pattern_trie_push_type(&c->type_trie, &type);
}


void load_builtins(context_t* c){
  add_basic_type(c, "Field");
  add_basic_type(c, "T");
}

