#include <stdlib.h>
#include <stdio.h>
#include <stdbool.h>

typedef struct{
  char* txt;
  int len;
}string_t;

typedef struct{
  string_t* names;
  int count;
}index_t;

bool is_whitespace(char c){
  return (c == '\t' || c == '\n' || c == ' ' || c == EOF);
}


char consume_whitespace(FILE* file){
  char ch;
  while((ch = fgetc(file)) != EOF && is_whitespace(ch)){

  }
  return ch;
}

void push_char(string_t* s, char c){
  s->len++;
  s->txt = realloc(s->txt, s->len * sizeof(char));
  s->txt[s->len - 1] = c;
}

string_t* push_str(index_t* i){
  int c = i->count++;
  i->names = realloc(i->names, i->count * sizeof(string_t));
  i->names[c] = (string_t){};
  return i->names + c;
}

void print_string(string_t* s,  FILE* dst){
  for(int i = 0; i < s->len; i++){
    char ch = s->txt[i];
    fputc(ch, dst);
  }
}

void read_block(FILE* srcfile, FILE* dstfile, string_t* s, index_t* idx){
  int bl = s->len;
  char ch;
  while(ch != EOF){
    ch = consume_whitespace(srcfile);
    if(ch == '}'){
      return;
    }
    while(!is_whitespace(ch) && ch != ':'){
      push_char(s, ch);
      ch = fgetc(srcfile);
    }
    if(ch != ':' && ch != '{'){
      ch = consume_whitespace(srcfile);
    }
    if(ch == ':'){
      fgetc(srcfile);
      ch = consume_whitespace(srcfile);
      fprintf(dstfile, "#define ");
      print_string(s, dstfile);
      fprintf(dstfile, " %i\n", idx->count);
      s->len = bl;
      
      string_t* str = push_str(idx);
      while(ch != EOF && !is_whitespace(ch)){
        push_char(str, ch);
        ch = fgetc(srcfile);
      }
    }
    else if(ch == '{'){
      push_char(s, '_');
      read_block(srcfile, dstfile, s, idx);
      s->len = bl;
    }
  }
}


int main(int argc, char* argv[]){
  if(argc != 4){
    printf("usage: index <error_src_file> <header_dst_file> <index_dst_file>");
    return 0;
  }


  FILE* error_src = fopen(argv[1], "r");
  if(!error_src){
    printf("could not open file \"%s\"", argv[1]);
    return 0;
  }

  FILE* header_dst = fopen(argv[2], "w");
  if(!header_dst){
    printf("could not open/create file \"%s\"", argv[2]);
    return 0;
  }

  FILE* index_dst = fopen(argv[3], "w");
  if(!index_dst){
    printf("could not open/create file \"%s\"", argv[3]);
    return 0;
  }

  string_t s = {.len = 0, .txt = NULL};
  push_char(&s, 'I');
  push_char(&s, '_');
  index_t idx = {.count = 0, .names = NULL};

  read_block(error_src, header_dst, &s, &idx);
  fprintf(header_dst, "\n#define instruction_count %i", idx.count);
  fprintf(header_dst, "\nextern const char* instruction_names[instruction_count];");
  fprintf(index_dst, "#include <dimension-IR/instruction_names.h>\n");
  fprintf(index_dst, "const char* instruction_names[] = {");
  for(int i = 0; i < idx.count; i++){
    fprintf(index_dst, "\"");
    print_string(idx.names + i, index_dst);
    fprintf(index_dst, "\",");
  }
  fprintf(index_dst, "};");

  free(s.txt);
  for(int i = 0; i < idx.count; i++){
    free(idx.names[i].txt);
  }
  free(idx.names);
  fclose(index_dst);
  fclose(error_src);
  fclose(header_dst);
}