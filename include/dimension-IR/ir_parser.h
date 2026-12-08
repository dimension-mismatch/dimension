#pragma once

#include <ir_constructs.h>
#include <context.h>
#include <stdint.h>

void parse_ir(tokenizer_t* tkzr, context_t* c, program_t* result, register_file_t rf);