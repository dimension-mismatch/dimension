#pragma once

#include <dimension-IR/program.h>
#include <context.h>
#include <stdint.h>

void parse_ir(tokenizer_t* tkzr, context_t* c, program_t* result);