#pragma once

#include <constructs.h>
#include <context.h>

void parse_file(tokenizer_t* tkzr, context_t* c, block_t* result);

void parse_block(tokenizer_t* tkzr, context_t* c, block_t* result);