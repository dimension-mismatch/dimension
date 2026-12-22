#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <colors.h>

#include <tokens/tokenizer.h>
#include <hash_table/hash_table.h>
#include <dimension-IR/instruction_names.h>

const int keyword_count = 9;
const char* keywords[] = {"type","is",  "has","oneof", "fn", "makes", "does", "priority", "return"};

const int directive_count = 3;
const char* directives[] = {"context", "info", "output"};

bool is_numeric(char c){
  return '0' <= c && c <= '9';
}

bool is_alphanumeric(char c){
  return ('a' <= c && c <= 'z') || ('A' <= c && c <= 'Z') || c == '_' || is_numeric(c);
}

bool is_whitespace(char c){
  return (c == '\t' || c == '\n' || c == ' ');
}

bool is_defined_symbol(char c){
  switch(c){
    case '(':
    case ')':
    case '[':
    case ']':
    case '{':
    case '}':
    case ':':
    case ',':
    case '~':
    case ';':
    case '\'':
    case '\"':
      return true;
    default:
      return false;
    
  }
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
  free(token->content);
  token->content = NULL;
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
      n->float_literal = atof(s);
      return;
  }
}


void print_token_with_info(token_t* token){
  printf("@(%d, %d): ", token->pos.line, token->pos.col);
  print_token(token);
}

void print_token(token_t* token){
  switch(token->type){
    case TK_NUMERIC:
      if(token->number.type >= NUM_FLOAT){
        printf(MAGENTA "%lf" RESET_COLOR, token->number.float_literal);
      }
      else{
        printf(MAGENTA "%lx" RESET_COLOR, token->number.int_literal);
      }
      
      break;
    case TK_IDENTIFIER:
      printf(CYAN "%s"   RESET_COLOR, token->content);
      break;
    case TK_BLOCK:
      printf(YELLOW);
      printf(token->is_open ? "{" : "}");
      printf(RESET_COLOR);
      break;
    case TK_TYPE:
      printf(YELLOW);
      printf(token->is_open ? "[" : "]");
      printf(RESET_COLOR);
      break;
    case TK_VECTOR:
      printf(YELLOW);
      printf(token->is_open ? "(" : ")");
      printf(RESET_COLOR);
      break;
    case TK_DECL:
      printf(BLUE);
      for(int i = 0; i <= token->decl_const_lvl; i++){ printf(":");}
      printf(RESET_COLOR);
      break;
    case TK_KEYWORD:
      printf(RED "%s" RESET_COLOR, keywords[token->keyword_id]);
      break;
    case TK_IR:
      printf(BLACK "~" RESET_COLOR);
      break;
    case TK_CHAR :
      printf(GREEN "\'%s\'" RESET_COLOR, token->content);
      break;
    case TK_STRING:
      printf(GREEN "\"%s\"" RESET_COLOR, token->content);
      break;
    case TK_FORCE_EXP_END:
      printf(BLACK "," RESET_COLOR);
      break;
    case TK_ENDLINE:
      printf(BLACK ";" RESET_COLOR);
      break;
    case TK_DIRECTIVE:
      printf(RED "%s" RESET_COLOR, token->content);
      break;
    case TK_ASSIGNMENT:
      printf(WHITE BOLD "=" RESET_COLOR);
      break;
    case TK_INSTRUCTION:
      printf(GREEN BOLD "%s" RESET_COLOR, instruction_names[token->keyword_id]);
      break;
    default:
      printf("NONE");
  }
}





void tokenizer_destroy(tokenizer_t* tokenizer){
  destroy_hash_table(&tokenizer->keyword_table);
  destroy_hash_table(&tokenizer->directive_table);
  destroy_hash_table(&tokenizer->instruction_table);
  for(int i = 0; i < TOKEN_BUFFER_SIZE; i++){
    destroy_token(tokenizer->buffer + i);
  }
  free(tokenizer->buffer);
  tokenizer->buffer = NULL;
}

bool next_char(char* ch, tokenizer_t* tkzr){
  *ch = fgetc(tkzr->file);
  if(*ch != EOF){
    tkzr->pos.col++;
    tkzr->pos.offset++;
    return true;
  }
  return false;
}

void undo_char(char ch, tokenizer_t* tkzr){
  tkzr->pos.col--;
  tkzr->pos.offset--;
  ungetc(ch, tkzr->file);
}

char consume_whitespace(tokenizer_t* tkzr, position_t* start_pos){
  char ch;
  position_t prev_pos = tkzr->pos;
  while(next_char(&ch, tkzr)){
    if(ch == '\n'){
      tkzr->pos.col = 1;
      tkzr->pos.line++;
    }
    if(!is_whitespace(ch)){
      break;
    }
    prev_pos = tkzr->pos;
  }
  *start_pos = prev_pos;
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
    if(ch == 'e' || ch == 'E'){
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
    token->decl_const_lvl++;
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

void finish_ir_identifer_token(token_t* token, tokenizer_t* tkzr){
  char ch;
  while(next_char(&ch, tkzr) && !is_whitespace(ch) && ch != '='){
    push_char(token, ch);
  }
  undo_char(ch, tkzr);
}

void finish_symbolic_token(token_t* token, tokenizer_t* tkzr){
  char ch;
  while(next_char(&ch, tkzr) && !is_whitespace(ch) && !is_alphanumeric(ch) && !is_defined_symbol(ch)){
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

  char ch = consume_whitespace(tkzr, &token->pos);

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
    destroy_token(token);
    return;
  }
  if(tkzr->pos.in_IR){
    if(ch == '='){
      token->type = TK_ASSIGNMENT;
      return;
    }
    if(ch == '~'){
      token->type = TK_IR;
      tkzr->pos.in_IR = false;
      return;
    }
    token->type = TK_IDENTIFIER;
    finish_ir_identifer_token(token, tkzr);
    uint64_t* id = get_value_from_key(&tkzr->instruction_table, token->content);
    if(id){
      token->keyword_id = *id;
      token->type = TK_INSTRUCTION;
    }
    return;
  }


  if(ch == '#'){
    token->type = TK_DIRECTIVE;
    finish_identifier_token(token, tkzr);
    
    uint64_t* id = get_value_from_key(&tkzr->directive_table, token->content + 1);
    if(id){
      token->keyword_id = *id;
    }
    else{
      token->keyword_id = -1;
      
    }
    return;
  }
  


  
  token->type = TK_IDENTIFIER;
  if(is_alphanumeric(ch)){
    finish_identifier_token(token, tkzr);

    uint64_t* keyword_id = get_value_from_key(&tkzr->keyword_table, token->content);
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
      tkzr->pos.in_IR = true;
      break;
    case ';':
      token->type = TK_ENDLINE;
      break;
    case '\'':
      token->type = TK_CHAR;
      finish_char(token, tkzr);
      return;
    case '\"':
      token->type = TK_STRING;
      finish_string(token, tkzr);
      return;
    default:
      token->is_symbolic_identifier = true;
      finish_symbolic_token(token, tkzr);
      return;
  }
}

void add_token(tokenizer_t* tkzr){
  if(tkzr->buffer_length == TOKEN_BUFFER_SIZE){
    return;
  }
  tkzr->buffer_length++;

  read_token(tkzr->buffer + tkzr->buffer_back, tkzr);
  tkzr->buffer_back = (tkzr->buffer_back + 1 == TOKEN_BUFFER_SIZE) ? 0 : tkzr->buffer_back + 1;
}

void take_token(tokenizer_t* tkzr){
  if(tkzr->buffer_length == 0) return;
  tkzr->buffer_length--;
  destroy_token(tkzr->buffer + tkzr->buffer_front);

  tkzr->buffer_front++;
  if(tkzr->buffer_front == TOKEN_BUFFER_SIZE) tkzr->buffer_front = 0;
}


void tokenizer_init(tokenizer_t* tokenizer, FILE* file){
  tokenizer->pos = (position_t){.col = 1, .line = 1, .offset = 0, .in_IR = false};
  tokenizer->file = file;
  tokenizer->buffer = calloc(TOKEN_BUFFER_SIZE, sizeof(token_t));

  tokenizer->buffer_front = 0;
  tokenizer->buffer_back = 0;
  tokenizer->buffer_length = 0;

  //Creating a table to look up keywords
  init_hash_table_from_array(&tokenizer->keyword_table, keywords, keyword_count);
  init_hash_table_from_array(&tokenizer->directive_table, directives, directive_count);
  init_hash_table_from_array(&tokenizer->instruction_table, instruction_names, instruction_count);

  for(int i = 0; i < TOKEN_BUFFER_SIZE; i++){
    add_token(tokenizer);
  }
}

token_t* current_token(tokenizer_t* tkzr){
  return tkzr->buffer + tkzr->buffer_front;
}

token_t* next_token(tokenizer_t* tkzr){
  take_token(tkzr);
  add_token(tkzr);
  return current_token(tkzr);
}

token_t* lookahead_token(tokenizer_t* tkzr, int lookahead){
  return tkzr->buffer + (tkzr->buffer_front + lookahead) % TOKEN_BUFFER_SIZE;
}

bool is_asterisk(token_t* token){
  return token->length == 1 && token->type == TK_IDENTIFIER && token->content[0] == '*';
}
token_t* next_newline(tokenizer_t* tkzr){
  token_t* t = current_token(tkzr);
  while(t->type != TK_ENDLINE && t->type != TK_NONE){
    t = next_token(tkzr);
  }
  return t;
}
void tkzr_goto(tokenizer_t* tkzr, position_t dst){
  tkzr->pos = dst;
  fseek(tkzr->file, dst.offset, SEEK_SET);
}

void tokenize_at(token_t* token, tokenizer_t* tkzr, position_t pos){
  tkzr_goto(tkzr, pos);
  read_token(token, tkzr);
}