#include <dimension-IR/instruction_names.h>

//NOTE: also update instruction count in the header file
const char* instruction_names[instruction_count] =
 {"+", "-", "*", "/", ">", "<", ">=", "<=", "min", "max", 
  "u+", "u-", "u*", "u/", "u>", "u<", "u>=", "u<=", "umin", "umax", 
  "f+", "f-", "f*", "f/", "f>", "f<", "f>=", "f<=", "fmin", "fmax", 
  "==", "deref", ">>", "<<", "&", "|", "^", "&&", "||", "^^", "syscall", "nop"};