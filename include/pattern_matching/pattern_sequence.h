#pragma once
#include <constructs.h>
#include <context.h>

typedef enum{
  PSEQ_EMPTY,
  PSEQ_TYPE_ID,
  PSEQ_IDENTIFIER,
  PSEQ_EXPRESSION,
  PSEQ_PARAMETER,
}p_sequence_entry_type_t;

typedef struct{
  p_sequence_entry_type_t type;
  union{
    int empty_jump;
    struct{
      pattern_type_t* type_id;
      type_identifier_t* resolution;
    };
    int identifier;
    struct{
      type_identifier_t* return_type;
      expression_t* base_value;
    };
    struct{
      pattern_type_t* var_type;
      expression_t* var_read;
      const_lvl_t const_lvl;
    };
  };
}p_sequence_entry_t;


typedef struct{
  p_sequence_entry_t* entries;
  int entry_count;
  int array_size;
}p_sequence_t;

void p_sequence_init(p_sequence_t* sequence);

p_sequence_entry_t* p_push_entry(p_sequence_t* sequence);

void init_p_sequence_expression_entry(p_sequence_entry_t* entry);

void init_p_sequence_type_identifier_entry(p_sequence_entry_t* entry);

void init_p_sequence_identifier_entry(p_sequence_entry_t* entry);

void init_p_sequence_parameter_entry(p_sequence_entry_t* entry);


void p_sequence_destroy(p_sequence_t* sequence);



int p_next_entry(p_sequence_t* sequence, int i);

void p_remove_entry(p_sequence_t* seq, int i);


void print_p_sequence(p_sequence_t* seq, context_t* context);

pattern_type_t p_sequence_entry_take_type_id(p_sequence_entry_t* entry);

type_identifier_t p_sequence_entry_take_resolution(p_sequence_entry_t* entry);
