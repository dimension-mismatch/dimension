#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include <tokens/tokenizer.h>
#include <colors.h>
#include <parser/parser.h>
#include <pattern_matching/pattern_trie.h>


#include <context.h>

#include <utils/printing.h>
#include <utils/destruction.h>

#include <compiler/compiler.h>

#define LOGO_FILE "txt/logo.txt"

void print_logo(){
  FILE* file = fopen(LOGO_FILE, "r");
  if(!file) printf(RED BOLD "[Dimension Logo Here]" RESET_COLOR);
  printf(MAGENTA);
  char ch;
  while((ch = fgetc(file)) != EOF){
    printf("%c", ch);
  }
  printf(RESET_COLOR "\n");
  fclose(file);
}


int main(int argc, char* argv[]){
  if(argc != 2 && argc != 3){
    print_logo();
    
    printf("To compile a .dmsn file, run " WHITE BOLD  "dmsn (filename)\n" RESET_COLOR);
    exit(1);
  }
  
  FILE* file;
  file = fopen(argv[1], "r");
  if(file == NULL){
    printf("Could not read file %s\n", argv[1]);
    exit(1);
  }
  
  error_manager_t errors;
  error_manager_init(&errors);
  tokenizer_t tkzr;
  tokenizer_init(&tkzr, file);
  context_t c;
  context_init(&c, &errors);
  block_t ast;
  parse_file(&tkzr, &c, &ast);

  error_printout(&errors, &tkzr);
  tokenizer_destroy(&tkzr);
  context_destroy(&c);
  destroy_error_manager(&errors);

  destroy_block(&ast);

  fclose(file);

  

  return 0;
}