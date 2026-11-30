#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <colors.h>

#include <tokens/tokenizer.h>
#include <hash_table/hash_table.h>

bool is_numeric(char c){
  return '0' <= c && c <= '9';
}

bool is_alphanumeric(char c){
  return ('a' <= c && c <= 'z') || ('A' <= c && c <= 'Z') || c == '_' || is_numeric(c);
}

bool is_whitespace(char c){
  return (c == '\t' || c == '\n' || c == ' ');
}

void token_init(token_t* token){
  token->length = 0;
  token->content = malloc(sizeof(char));
  token->content[0] = '\0';
  token->type = TK_NONE;
}

void push_char(token_t* token, char next){
  token->length++;
  token->content = realloc(token->content, (token->length + 1) * sizeof(char));
  token->content[token->length - 1] = next;
  token->content[token->length] = '\0';
}

void pop_char(token_t* token){
  if(token->length> 0){
    token->content[token->length - 1] = '\0';
    token->content = realloc(token->content, token->length * sizeof(char));
    token->length--;
  }
}

void destroy_token(token_t* token){
  if(token->length > 0){
    token->length = 0;
    free(token->content);
    token->content = NULL;
  }
}

void parse_numeric_value(token_t* token){
  numeric_literal_t* n = &token->number;
  char* s = token->content;
  int l = token->length;
  n->int_literal = 0;
  switch(n->type){
    case NUM_DECIMAL_INT:
      for(int i = 0; i < l; i++){
        n->int_literal = n->int_literal * 10;
        if(s[i] >= '0' && s[i] <= '9'){
          n->int_literal = n->int_literal + (s[i] - '0');
        }
        else{
          //Throw errors in tokenizer?
        }
      }
      return;
    case NUM_BINARY_INT:
      for(int i = 2; i < l; i++){
        n->int_literal = n->int_literal << 1;
        if(s[i] >= '0' && s[i] <= '1'){
          n->int_literal = n->int_literal | (s[i] - '0');
        }
        else{
          //Throw errors in tokenizer?
        }
      }
      return;
    case NUM_OCTAL_INT:
      for(int i = 2; i < l; i++){
        n->int_literal = n->int_literal << 3;
        if(s[i] >= '0' && s[i] <= '7'){
          n->int_literal = n->int_literal | (s[i] - '0');
        }
        else{
          //Throw errors in tokenizer?
        }
      }
      return;
    case NUM_HEX_INT:
      for(int i = 2; i < l; i++){
        n->int_literal = n->int_literal << 4;
        if(s[i] >= '0' && s[i] <= '7'){
          n->int_literal = n->int_literal | (s[i] - '0');
        }
        else if(s[i] >= 'a' && s[i] <= 'f'){
          n->int_literal = n->int_literal | (s[i] - 'a' + 10);
        }
        else if(s[i] >= 'A' && s[i] <= 'F'){
          n->int_literal = n->int_literal | (s[i] - 'A' + 10);
        }
        else{
          //Throw errors in tokenizer?
        }  
      }
      return;
    case NUM_FLOAT:
    case NUM_SCI_FLOAT:
      n->float_literal = 2.71828;
      return;
  }
}


void print_token(token_t* token){
  printf("%s", token->content);
}

void print_token_with_info(token_t* token){
  printf("@(%d, %d): ", token->line, token->col);
    switch(token->type){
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
        printf(GREEN "STRING        " RESET_COLOR);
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
    print_token(token);
    if(token->type == TK_NUMERIC){
      printf(GREEN " 0x%lx" RESET_COLOR, token->number.int_literal);
    }
    printf("\n");
}


void tokenizer_init(tokenizer_t* tokenizer, FILE* file){
  tokenizer->col = 0;
  tokenizer->line = 1;
  tokenizer->file = file;
  //Creating a table to look up keywords
  int keyword_count = 9;
  const char* keywords[] = {"type","is",  "has","oneof", "fn", "makes", "does", "priority", "return"};
  init_hash_table_from_array(&tokenizer->keyword_table, keywords, keyword_count);
}


void tokenizer_destroy(tokenizer_t* tokenizer){
  destroy_hash_table(&tokenizer->keyword_table);
}

bool next_char(char* ch, tokenizer_t* tkzr){
  *ch = fgetc(tkzr->file);
  tkzr->col++;
  return *ch != EOF;
}

void undo_char(char ch, tokenizer_t* tkzr){
  tkzr->col--;
  ungetc(ch, tkzr->file);
}

char consume_whitespace(tokenizer_t* tkzr){
  char ch;
  while(next_char(&ch, tkzr)){
    if(ch == '\n'){
      tkzr->col = 0;
      tkzr->line++;
    }
    if(!is_whitespace(ch)){
      return ch;
    }
  }
  return ch;
}

bool valid_numeric_char(token_t* token, char ch){
  numeric_literal_t* num = &token->number;
  //Handle interpretation of different numeric literals:
  // plain digits (e.g. 12345) are NUM_DECIMAL_INT
  // binary, octal and hex (e.g. 0b1101, 0o31, 0xff0f3) are NUM_BINARY_INT, NUM_OCTAL_INT, NUM_HEX_INT
  // floats (e.g. 3.14159) are NUM_FLOAT
  // scientific notation (e.g. 6.022e23) is NUM_SCI_FLOAT
  if(num->type == NUM_DECIMAL_INT){
    if(token->length == 1 && token->content[0] == '0'){
      switch(ch){
        case 'x' :
          num->type = NUM_HEX_INT;
          break;
        case 'o':
          num->type = NUM_OCTAL_INT;
          break;
        case 'b':
          num->type = NUM_BINARY_INT;
          break;
        default: 
          return false;
      }
      return true;
    }
    if(ch == '.'){
      num->type = NUM_FLOAT;
      return true;
    }
  }

  if(num->type == NUM_DECIMAL_INT || num->type == NUM_FLOAT){
    if(ch == 'e'){
      num->type = NUM_SCI_FLOAT;
      return true;
    }
  }
  if(num->type == NUM_SCI_FLOAT && token->content[token->length - 1] == 'e' && ch == '-'){
    return true;
  }
  if(num->type == NUM_HEX_INT && (('a' <= ch && ch <= 'f') || ('A' <= ch && ch <= 'F'))){
    return true;
  }
  return is_numeric(ch);
}

void finish_numeric_token(token_t* token, tokenizer_t* tkzr){
  char ch;
  while(next_char(&ch, tkzr) && !is_whitespace(ch)){
    if(!valid_numeric_char(token, ch)){
      break;
    }
    push_char(token, ch);
    
  }
  undo_char(ch, tkzr);
}

void finish_declaration_token(token_t* token, tokenizer_t* tkzr){
  char ch;
  while(next_char(&ch, tkzr) && !is_whitespace(ch) && ch == ':'){
    if(token->length > 2){
      break;
    }
    push_char(token, ch);
  }
  undo_char(ch, tkzr);
}

void finish_identifier_token(token_t* token, tokenizer_t* tkzr){
  char ch;
  while(next_char(&ch, tkzr) && !is_whitespace(ch) && is_alphanumeric(ch)){
    push_char(token, ch);
  }
  undo_char(ch, tkzr);
}

void finish_symbolic_token(token_t* token, tokenizer_t* tkzr){
  char ch;
  while(next_char(&ch, tkzr) && !is_whitespace(ch) && !is_alphanumeric(ch)){
    push_char(token, ch);
  }
  undo_char(ch, tkzr);
}

void finish_string(token_t* token, tokenizer_t* tkzr){
  char ch;
  while(next_char(&ch, tkzr) && ch != '\"'){
    push_char(token, ch);
  }
}

void finish_char(token_t* token, tokenizer_t* tkzr){
  char ch;
  while(next_char(&ch, tkzr) && ch != '\''){
    push_char(token, ch);
  }
}


void read_token(token_t* token, tokenizer_t* tkzr){

  *token = (token_t){.length = 0, .content = NULL, .type = TK_NONE};

  char ch = consume_whitespace(tkzr);
  token->line = tkzr->line;
  token->col = tkzr->col;
  if(ch == EOF){
    token->type = TK_NONE;
    return;
  }
  if(ch != '\"' && ch != '\''){
    push_char(token, ch);
  }
  

  if(is_numeric(ch)){
    token->type = TK_NUMERIC;
    token->number.type = NUM_DECIMAL_INT;
    finish_numeric_token(token, tkzr);
    parse_numeric_value(token);
    return;
  }
  
  token->type = TK_IDENTIFIER;
  if(is_alphanumeric(ch)){
    finish_identifier_token(token, tkzr);

    int* keyword_id = get_value_from_key(&tkzr->keyword_table, token->content);
    if(keyword_id){
      token->type = TK_KEYWORD;
      token->keyword_id = *keyword_id;
    }
    return;
  }

  switch(ch){
    case ')':
    case '(':
      token->type = TK_VECTOR;
      token->is_open = (ch == '(');
      break;
    case '[':
    case ']':
      token->type = TK_TYPE;
      token->is_open = (ch == '[');
      break;
    case '{':
    case '}':
      token->type = TK_BLOCK;
      token->is_open = (ch == '{');
      break;
    case ':':
      token->type = TK_DECL;
      token->decl_const_lvl = 0;
      finish_declaration_token(token, tkzr);
      break;
    case ',':
      token->type = TK_FORCE_EXP_END;
      break;
    case '~':
      token->type = TK_IR;
      break;
    case ';':
      token->type = TK_ENDLINE;
      break;
    case '\'':
      token->type = TK_CHAR;
      finish_char(token, tkzr);
      break;
    case '\"':
      token->type = TK_STRING;
      finish_string(token, tkzr);
      break;
    default:
      token->is_symbolic_identifier = true;
      finish_symbolic_token(token, tkzr);
  }
}