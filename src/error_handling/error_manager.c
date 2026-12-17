#include <error_handling/error_manager.h>

#include <colors.h>

#include <utils/printing.h>

#include <stdio.h>
#include <stdlib.h>

#include <error_index.h>

void error_manager_init(error_manager_t* new){
  new->error_count = 0;
  new->errors = NULL;
}

void throw_error(error_manager_t* errors, int id, position_t pos){
  errors->error_count++;
  errors->errors = realloc(errors->errors, errors->error_count * sizeof(error_t));
  error_t err = {id, 0, NULL, pos};
  errors->errors[errors->error_count - 1] = err;
}

void err_arg(error_manager_t* errors, error_arg_t arg){
  error_t* err = errors->errors + errors->error_count - 1;

  err->arg_c++;
  err->arg_v = realloc(err->arg_v, err->arg_c * sizeof(error_arg_t));
  err->arg_v[err->arg_c - 1] = arg;
}

void err_expression_arg(error_manager_t* errors, expression_t* exp){
  error_arg_t arg = {.type = ERR_EXPRESSION, .exp = exp};
  err_arg(errors, arg);
}

void err_type_arg(error_manager_t* errors, type_identifier_t* type){
  error_arg_t arg = {.type = ERR_TYPE, .type_id = type};
  err_arg(errors, arg);
}

void err_function_arg(error_manager_t* errors, int fn_id){
  error_arg_t arg = {.type = ERR_FUNCTION, .function_id = fn_id};
  err_arg(errors, arg);
}


void print_error(FILE* error_src_txt, error_manager_t* manager, int error, tokenizer_t* tkzr){
  error_t err = manager->errors[error];
  if(err.err_num > error_count){
    printf("unknown error: %i\n", err.err_num);
    
  }
  fseek(error_src_txt, error_index[err.err_num], SEEK_SET);
  char c;
  printf(RED BOLD);
  while((c = fgetc(error_src_txt)) != '|' && c != '~' && c != EOF){
    putc(c, stdout);
  }
  printf(RESET_COLOR);
  if(c == '~') return;
  int in_quote = 0;
  int arg_i = 0;
  while((c = fgetc(error_src_txt)) != '~' && c != EOF){
    if(c == '@'){
      printf("at " BLUE "(Line " BOLD "%d" UNBOLD ", Col" BOLD " %d" UNBOLD " #%d):\n        " RESET_COLOR, err.pos.line, err.pos.col, err.pos.offset);
    }
    else if(c == '\''){
      in_quote = 1 - in_quote;
      printf(in_quote? YELLOW BOLD : RESET_COLOR);
    }
    else if(c == '\"'){
      in_quote = 1 - in_quote;
      if(in_quote) printf(YELLOW BOLD);
      printf("\'");
      if(!in_quote) printf(RESET_COLOR);
    }
    else if(c == '#'){
      c = fgetc(error_src_txt);
      if(c == 'T'){
        //printf("%s", token.content);
        token_t t;
        tokenize_at(&t, tkzr, err.pos);
        if(t.type == TK_NONE){
          printf("EOF");
        }
        else{
          printf("%s", t.content);
        }
        destroy_token(&t);
        //printf("[token]");
      }
      if (c == 't'){
        error_arg_t arg = err.arg_v[arg_i];
        if(arg.type == ERR_TYPE){
          //print_type_identifier(arg.type_id, context);
        }
        arg_i++;
      }
      
    }
    else{
      putc(c, stdout);
    }
  }
  printf(GREEN " (#%d)" RESET_COLOR, manager->errors[error].err_num);
  printf("\n\n");
}

void error_printout(error_manager_t* manager, tokenizer_t* tkzr){
  if(manager->error_count == 0){
    printf(GREEN BOLD "Compile Successful! :)\n" RESET_COLOR);
    return;
  }
  FILE* error_src_txt = fopen(ERROR_FILE_PATH, "r");
  printf(RED BOLD "\nCompile Failed\n" RESET_COLOR);
  if(manager->error_count == 1){
    printf("Found 1 Error:\n\n");
  }
  else{
    printf("Found %d Errors:\n\n", manager->error_count);
  }
  
  for(int i = 0; i < manager->error_count; i++){
    printf(WHITE BOLD "(%d/%d) : " RESET_COLOR, i + 1, manager->error_count);
    print_error(error_src_txt, manager, i, tkzr);
  }
  fclose(error_src_txt);
}
void destroy_error(error_t* error){
  free(error->arg_v);
  error->arg_c = 0;
  error->arg_v = NULL;
}
void destroy_error_manager(error_manager_t* errors){
  free(errors->index);
  errors->err_id_count = 0;
  errors->index = NULL;
  
  for(int i = 0; i < errors->error_count; i++){
    destroy_error(errors->errors + i);
  }
  free(errors->errors);
  errors->error_count = 0;
  errors->errors = NULL;
}