#pragma once

#include <constructs.h>
#include <pattern_matching/sequence.h>
#include <pattern_matching/pattern_sequence.h>
#include <context.h>




void build_expression(sequence_t* sequence, pattern_trie_t* fn_trie, expression_t* result, type_identifier_t* return_type);
void build_type_id(sequence_t* sequence, pattern_trie_t* type_trie, type_identifier_t* result);

void build_pattern_type(p_sequence_t* sequence, pattern_trie_t* type_trie, pattern_type_t* result, type_identifier_t* resolution);