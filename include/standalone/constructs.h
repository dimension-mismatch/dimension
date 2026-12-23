#pragma once
#include <tokens/tokenizer.h>
#include <dimension-IR/program.h>
#include <stdbool.h>

struct type_identifier;
struct variable_declaration;
struct pattern;
struct pattern_type;
struct type_argument;
struct pattern_variable;

typedef enum expression_type{
  EXP_FUNCTION_CALL,
  EXP_VALUE_LITERAL,
  EXP_VECTOR,
  EXP_READ_VAR,
  EXP_FIELD,
}expression_type_t;

typedef enum value_type{
  VAL_INT,
  VAL_UNSIGNED,
  VAL_FLOAT,
  VAL_CHAR,
  VAL_STRING,
}value_type_t;

typedef enum constant_level{
  CL_MUTABLE,
  CL_CONST,
  CL_SUPERCONST,
}const_lvl_t;

typedef struct expression{
  hash_t hash;
  expression_type_t type;
  const_lvl_t const_lvl;
  union{
    struct {
      uint16_t fn_id;
      uint8_t exp_count;
      uint8_t type_count;
      struct expression* exp_args;
      struct type_identifier* type_args;
    } function_call;
    struct{
      value_type_t type;
      union{
        int64_t i;
        uint64_t u;
        double f;
        char c;
        char* s;
      };
    } value_literal;
    struct{
      int component_count;
      struct expression* components;
    } vector;
    int read_var_id;
  };
}expression_t;

typedef struct block{
  int line_count;
  expression_t* lines;
}block_t;

typedef struct dimension_array{
  unsigned int dimension_count;
  expression_t* dimensions;
}dimension_array_t;

typedef enum{
  TYPE_ID_RAW_BITS,
  TYPE_ID_VECTOR,
  TYPE_ID_CALL,
  TYPE_ID_PARAM
}type_id_type;

typedef struct type_identifier{
  hash_t hash;
  dimension_array_t dimensions;
  type_id_type type;
  union{
    expression_t size; //Raw bits
    struct{
      uint16_t type_id;
      uint8_t exp_count;
      uint8_t type_count;
      expression_t* exp_args;
      struct type_identifier* type_args;
    }; //call to existing type
    struct{
      int component_count;
      struct type_identifier* components;
    }; //vector type
    int read_var_id; //parameterized with a variable
  };
}type_identifier_t;

typedef struct variable_declaration{
  int var_name;
  const_lvl_t constant_lvl;
  type_identifier_t type;
}variable_declaration_t;



typedef struct pattern_dimension_array{
  unsigned int dimension_count;
  struct pattern_value* dimensions;
}pattern_dimension_array_t;

typedef struct pattern_type{
  hash_t hash;
  type_id_type type;
  union{
    struct pattern_value* size; //Raw bits
    struct{
      uint16_t type_id;
      uint8_t exp_count;
      uint8_t type_count;
      struct pattern_value* exp_args;
      struct pattern_type* type_args;
    }; //call to existing type
    struct{
      int component_count;
      struct pattern_type* components;
    }; //vector type
    struct{
      bool is_param;
      int read_var_id;
    };
  };
  pattern_dimension_array_t dimensions;
}pattern_type_t;

typedef struct pattern_variable{
  const_lvl_t constant_lvl;
  pattern_type_t type;
}pattern_variable_t;


typedef struct pattern_value{
  bool is_param;
  union{
    expression_t base_value;
    struct pattern_variable param;
  };
}pattern_value_t;


typedef enum pattern_entry_type{
  PATTERN_VARIABLE,
  PATTERN_IDENTIFIER,
  PATTERN_TYPE,
} pattern_entry_type_t;

typedef struct pattern_entry{
  pattern_entry_type_t type;
  union{
    pattern_variable_t variable;
    int identifier;
    pattern_type_t pattern_type;
  };
}pattern_entry_t;


typedef struct pattern{
  int entry_count;
  int exp_count;
  int type_count;
  pattern_entry_t* entries;
}pattern_t;

typedef struct type_entry{
  bool is_vector;
  int name;
  const_lvl_t const_lvl;
  union{
    type_identifier_t base;
    struct{
      uint16_t component_count;
      struct type_entry* components;
      bool is_enum;
    } subvector;
  };
}type_entry_t;

typedef struct type_declaration{
  pattern_t match_pattern;
  bool is_builtin;
  bool is_is;
  type_entry_t entry;

  bool is_static_size;
  union{
    uint64_t size;
    program_t compute_size;
  };
} type_declaration_t;

typedef struct function_definition{
  pattern_t match;
  type_identifier_t return_type;
  int priority;
  bool is_IR;
  union{
    block_t body;
    program_t ir;
  };
}function_definition_t;

