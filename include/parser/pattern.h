#pragma once
#include <constructs.h>
#include <tokens/tokenizer.h>
#include <context.h>


void parse_pattern(tokenizer_t* tkzr, context_t* c, token_type_t end_type, pattern_t* result);