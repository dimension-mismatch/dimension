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



char* message = "  ╔═╗             DIMENSION [v0.0.1]\n╔═╝ ║╔═╗╔═════╗\n║ ║ ║║ ║║ ║ ║ ║\n╠═══╣╠═╩╩╦╬═╩═╣\n║ ═ ║║ ║ ║║ ══╣\n║ ══╣║ ║ ║╠══ ║\n╠═╦╦╩╩═╩═╣╠═══╣ \n║ ║║ ═══ ║║ ║ ║\n╚═╝╚═════╝╚═╩═╝\n";
int main(int argc, char* argv[]){
  if(argc != 2 && argc != 3){
    printf(GREEN BOLD "%s" RESET_COLOR, message);
    printf("To compile a .dmsn file, run " WHITE BOLD  "dmsn <filename>.dmsn\n" RESET_COLOR);
    exit(1);
  }
  
  FILE* file;
  file = fopen(argv[1], "r");
  if(file == NULL){
    printf("Could not read file %s\n", argv[1]);
    exit(1);
  }
  
  
  tokenizer_t tkzr;
  tokenizer_init(&tkzr, file);
  context_t c;
  context_init(&c);
  block_t ast;
  parse_file(&tkzr, &c, &ast);

  context_error_printout(&c, &tkzr);
  
  //print_block(&ast, &c);

  tokenizer_destroy(&tkzr);
  context_destroy(&c);

  destroy_block(&ast);

  fclose(file);

  

  return 0;
}