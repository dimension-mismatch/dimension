#include <dimension-IR/ir_printing.h>
#include <dimension-IR/instruction_names.h>
#include <dimension-IR/program.h>
#include <colors.h>


#include <stdio.h>



void print_value(ir_value_t* value){
  switch(value->type){
    case VAL_REGISTER:
      printf(CYAN BOLD "R%lu" RESET_COLOR, value->data);
      break;
    case VAL_LITERAL:
      printf(MAGENTA BOLD);
      printf("%lu", value->data);
      printf(RESET_COLOR);
      break;
  }
}


void print_instruction(instruction_t* instruction){
  for(int i = 0; i < 2; i++){
    printf(" ");
  }
  if(instruction->dest_register == -2){
    printf(RED BOLD "return " RESET_COLOR);
  }
  else if(instruction->dest_register != -1){
    printf(CYAN BOLD "R%lu " RESET_COLOR " = ", instruction->dest_register);
  }
  
  
  printf(GREEN BOLD "%s " RESET_COLOR, instruction_names[instruction->opcode]);
  print_value(&instruction->a1);
  printf(", ");
  print_value(&instruction->a2);
  
}
void print_program(program_t* p){
  printf("{\n");
  for(int i = 0; i < p->length ; i++){
    print_instruction(p->instructions + i);
    printf("\n");
  }
  printf("}\n");
}



