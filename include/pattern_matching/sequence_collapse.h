#pragma once 
#include <pattern_matching/pattern_trie.h>
#include <pattern_matching/sequence.h>
#include <context.h>

void collapse_sequence(pattern_trie_t* trie, sequence_t* seq, variable_table_t* vt);