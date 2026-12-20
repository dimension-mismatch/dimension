#include <stdlib.h>
#include <stdio.h>
#include <stdbool.h>

typedef struct{
  char* txt;
  int len;
}string_t;

typedef struct{
  long* offsets;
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

void push_index(index_t* i, long offset){
  i->count++;
  i->offsets = realloc(i->offsets, i->count * sizeof(long));
  i->offsets[i->count - 1] = offset;
}

void print_string(string_t* s, int id,  FILE* dst){
  fprintf(dst, " #define %s %i\n", s->txt, id);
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
      ungetc(consume_whitespace(srcfile), srcfile);
      push_char(s, '\0');
      print_string(s, idx->count, dstfile);
      s->len = bl;
      push_index(idx, ftell(srcfile));
      while(ch != EOF && ch != '~'){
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
  push_char(&s, 'E');
  push_char(&s, '_');
  index_t idx = {.count = 0, .offsets = NULL};

  read_block(error_src, header_dst, &s, &idx);

  fprintf(index_dst, "#define ERROR_FILE_PATH \"%s\"\n", argv[1]);
  fprintf(index_dst, "int error_count = %i;\n", idx.count);
  fprintf(index_dst, "int error_index[] = {");
  for(int i = 0; i < idx.count; i++){
    fprintf(index_dst, "%li,", idx.offsets[i]);
  }
  fprintf(index_dst, "};");

  free(s.txt);
  free(idx.offsets);
  fclose(index_dst);
  fclose(error_src);
  fclose(header_dst);
}