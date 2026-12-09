#include <stdlib.h>
#include <stdio.h>
#include <tokens/tokenizer.h>
#include <colors.h>

#include <parser/expression.h>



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
    printf("Could not read file %s", argv[1]);
    exit(1);
  }
  
 
  token_t* token;
  tokenizer_t tkzr;
  int line = 1;
  int col = 1;
  tokenizer_init(&tkzr, file);

  printf(detect_type_identifier(&tkzr) ? "detected type id\n" : "did not detect type id \n");
  for(int i = 0; i < 50; i++){
    token = next_token(&tkzr);
    if(token->type == TK_NONE){
      break;
    }
    while(line < token->pos.line){
      line++;
      printf("\n"); 
      col = 1;
    }
    while(col < token->pos.col){
      col++;
      printf(" ");
    }
   

    print_token(token);
    col += token->length;
    
  }
  printf("\n");
  tokenizer_destroy(&tkzr);

  fseek(file, 0, SEEK_SET);
  tokenizer_init(&tkzr, file);
  for(int i = 0; i < 50; i++){
    token = next_token(&tkzr);
    if(token->type == TK_NONE){
      break;
    }
    print_token_with_info(token);
    printf("\n");
    
  }
  tokenizer_destroy(&tkzr);

  


  return 0;
}