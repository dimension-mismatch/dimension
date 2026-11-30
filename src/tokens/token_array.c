#include <tokens/token_array.h>
#include <stdlib.h>
#include <colors.h>

void init_token_array(token_array_t* tokens){
  tokens->token_count = 0;
  tokens->tokens = NULL;
}

void push_token_to_array(token_array_t* array, token_t token){
  array->token_count++;
  array->tokens = realloc(array->tokens, array->token_count * sizeof(token_t));
  array->tokens[array->token_count - 1] = token;
}

void destroy_token_array(token_array_t* array){
  for(int i = 0; i < array->token_count; i++){
    destroy_token(array->tokens + i);
  }
  free(array->tokens);
  array->tokens = NULL;
  array->token_count = 0;
}

void print_token_array(token_array_t* tokens){
  for(int i = 0; i < tokens->token_count; i++){
    printf("Token #%d @(%d, %d): ", i, tokens->tokens[i].line, tokens->tokens[i].col);
    switch(tokens->tokens[i].type){
      case TK_NUMERIC:
        printf(MAGENTA "NUMERIC     " RESET_COLOR);
        break;
      case TK_IDENTIFIER:
        printf(CYAN "IDENTIFIER  "   RESET_COLOR);
        break;
      case TK_BLOCK:
      case TK_TYPE:
      case TK_VECTOR:
        printf(YELLOW "CONTAINER   " RESET_COLOR);
        break;
      case TK_DECL:
        printf(BLUE "DECLARATION " RESET_COLOR);
        break;
      case TK_KEYWORD:
        printf(RED "KEYWORD     " RESET_COLOR);
        break;
      case TK_IR:
        printf(BLACK "IR          " RESET_COLOR);
        break;
      case TK_CHAR :
        printf(GREEN "CHAR        " RESET_COLOR);
        break;
      case TK_STRING:
        printf(GREEN "CHAR        " RESET_COLOR);
        break;
      case TK_FORCE_EXP_END:
        printf(BLACK "COMMA       " RESET_COLOR);
        break;
      case TK_ENDLINE:
        printf(BLACK "SEMICOLON       " RESET_COLOR);
        break;
      default:
        printf("NONE        ");
    }
    printf(" content: ");
    print_token(&(tokens->tokens[i]));
    if(tokens->tokens[i].type == TK_NUMERIC){
      printf(GREEN " 0x%lx" RESET_COLOR, tokens->tokens[i].number.int_literal);
    }
    printf("\n");
  }
}
