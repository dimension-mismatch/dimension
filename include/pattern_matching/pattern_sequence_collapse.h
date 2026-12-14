#pragma once

#include <pattern_matching/pattern_trie.h>
#include <pattern_matching/pattern_sequence.h>
#include <context.h>

void collapse_p_sequence(pattern_trie_t* trie, p_sequence_t* seq, context_t* c);