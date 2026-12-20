#include <dimension-IR/constant_folding.h>
#include <hash_table/hash_table.h>
#include <dimension-IR/ir_evaluation.h>
#include <dimension-IR/ir_printing.h>
#include <stdio.h>

void constant_fold_value(ir_value_t* value, int_hash_table_t* value_table){
  if(value->type == VAL_LITERAL) return;
  uint64_t* folded = get_value_from_int(value_table, value->data);
  if(folded){
    value->type = VAL_LITERAL;
    value->data = *folded;
  }
}

ir_value_t constant_fold_program(program_t* p){
  int_hash_table_t value_table;
  init_hash_table(&value_table);

  for(int i = 0; i < p->length; i++){
    instruction_t* instr = p->instructions + i;
    constant_fold_value(&instr->a1, &value_table);
    constant_fold_value(&instr->a2, &value_table);
    if(instr->a1.type == VAL_LITERAL && instr->a2.type == VAL_LITERAL){ 
      uint64_t result = evaluate_instruction(instr->opcode, instr->a1.data, instr->a2.data);
      hash_int_value(&value_table, instr->dest_register, result);
      *instr = (instruction_t){.opcode = 41, .a1 = literal_ir_value(0), .a2 = literal_ir_value(0), .dest_register = -1};

    }
  }

  
  ir_value_t out = register_ir_value(-2);
  constant_fold_value(&out, &value_table);
  destroy_int_hash_table(&value_table);
  return out;
}