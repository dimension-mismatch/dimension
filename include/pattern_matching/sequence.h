#pragma once
#include <constructs.h>
#include <hash_table/pattern_trie.h>
#include <context.h>

typedef enum{
  SEQ_EMPTY,
  SEQ_TYPE_ID,
  SEQ_IDENTIFIER,
  SEQ_EXPRESSION,
}sequence_entry_type_t;

typedef struct{
  sequence_entry_type_t type;
  union{
    int empty_jump;
    int identifier;
    struct{
      expression_t* exp;
      type_identifier_t* return_type;
    };
    type_identifier_t* type_id;
  };
}sequence_entry_t;



typedef struct{
  sequence_entry_t* entries;
  int entry_count;
  int array_size;
}sequence_t;

void sequence_init(sequence_t* sequence);

sequence_entry_t* push_entry(sequence_t* sequence);

void init_sequence_expression_entry(sequence_entry_t* entry);

void init_sequence_type_identifier_entry(sequence_entry_t* entry);

void init_sequence_identifier_entry(sequence_entry_t* entry);


void sequence_destroy(sequence_t* sequence);



int next_entry(sequence_t* sequence, int i);

void remove_entry(sequence_t* seq, int i);

void replace_match(sequence_t* seq, int match_index, int match_length, sequence_entry_t entry);


void construct_fn_call(sequence_t* seq, function_definition_t* fn, int fn_id, int entry_index);

void construct_type_call(sequence_t* seq, type_declaration_t* type, int type_id, int entry_index);

void construct_variable_read(sequence_t* seq, variable_declaration_t* var, int var_id, int entry_index);

void construct_match(sequence_t* seq, trie_match_result_t* match, int entry_index);

void print_sequence(sequence_t* seq, context_t* context);

expression_t sequence_entry_take_exp(sequence_entry_t* entry);

type_identifier_t sequence_entry_take_return_type(sequence_entry_t* entry);

type_identifier_t sequence_entry_take_type_id(sequence_entry_t* entry);