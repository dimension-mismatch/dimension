
#include <dimension-IR/instruction_names.h>

#include <stdlib.h>
#include <stdint.h>

union d2ic{
  uint64_t u;
  double d;
};

uint64_t d2i(double d){
  union d2ic result = {.d = d};
  return result.u;
}
uint64_t evaluate_instruction(uint8_t opcode, uint64_t op_a, uint64_t op_b){
  switch(opcode){
    case I_i_plus:
    case I_u_plus:
      return op_a + op_b;
    case I_i_minus:
    case I_u_minus: 
      return op_a - op_b;
    case I_u_times: 
      return op_a * op_b;
    case I_u_div:
      return op_a / op_b;
    case I_u_mod:
      return op_a % op_b;
    case I_u_gt:
      return op_a > op_b ? 1 : 0;
    case I_u_lt:
      return op_a < op_b ? 1 : 0;
    case I_u_ge: 
      return op_a >= op_b ? 1 : 0;
    case I_u_le:
      return op_a <= op_b ? 1 : 0;
    case I_u_min:
      return op_a < op_b ? op_a : op_b;
    case I_u_max: 
      return op_a > op_b ? op_a : op_b;
    case I_logical_cmp:
      return op_a == op_b;
    case I_mem_load: 
      return *(uint64_t*)(op_a + op_b);
    case I_bitwise_srl: 
      return op_a >> op_b;
    case I_bitwise_sll:
      return op_a << op_b;
    case I_bitwise_and: 
      return op_a & op_b;
    case I_bitwise_or:
      return op_a | op_b;
    case I_bitwise_xor: 
      return op_a ^ op_b;
    case I_logical_and:
      return op_a && op_b;
    case I_logical_or: 
      return op_a || op_b;
    case I_logical_xor: 
      return (op_a || op_b) && !(op_a && op_b);
    case I_nop:
      return 0;
    default:
      break;
  }
  int64_t i_a = (int64_t) op_a;
  int64_t i_b = (int64_t) op_b;
  switch(opcode){
    case I_i_times:
      return i_a * i_b;
    case I_i_div:
      return i_a / i_b;
    case I_i_gt:
      return i_a > i_b ? 1 : 0;
    case I_i_lt:
      return i_a < i_b ? 1 : 0;
    case I_i_ge:
      return i_a >= i_b ? 1 : 0;
    case I_i_le:
      return i_a <= i_b ? 1 : 0;
    case I_i_min:
      return i_a < i_b ? i_a : i_b;
    case I_i_max:
      return i_a > i_b ? i_a : i_b;
  }

  union d2ic A = {.u = op_a};
  union d2ic B = {.u = op_b};
  double d_a = A.d;
  double d_b = B.d;
  switch(opcode){
    case I_f_plus:
      return d2i(d_a + d_b);
    case I_f_minus:
      return d2i(d_a - d_b);
    case I_f_times:
      return d2i(d_a * d_b);
    case I_f_div:
      return d2i(d_a / d_b);
    case I_f_gt: 
      return d_a > d_b ? 1 : 0;
    case I_f_lt: 
      return d_a < d_b ? 1 : 0;
    case I_f_ge:
      return d_a >= d_b ? 1 : 0;
    case I_f_le:
      return d_a <= d_b ? 1 : 0;
    case I_f_min:
      return d2i(d_a < d_b ? d_a : d_b);
    case I_f_max:
      return d2i(d_a > d_b ? d_a : d_b);
  }
  return 0xed;
}
