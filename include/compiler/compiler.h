#pragma once

#include <dimension-IR/ir_construct_utils.h>
#include <construct_utils.h>

#include <dimension-IR/program_builder.h>

#include <hash_table/pattern_trie.h>

#include <context.h>



program_t compile_program(block_t ast, context_t* context);
ir_value_t compile_expression(expression_t* expr, program_t* program, context_t* c, hash_table_t* var_table);