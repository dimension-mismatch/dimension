#include <hash_table/fnv_hash.h>
#include <stdbool.h>


#define FNV_PRIME 1099511628211
#define FNV_OFFSET 1469598103934665603

void hash_push_int(hash_t* hash, uint64_t data){
  *hash = *hash ^ data;
  *hash *= FNV_PRIME;
}

void hash_push_string(hash_t* hash, const char* str){
  bool done = false;
  while(!done){
    hash_t next_chunk = 0;
    for(int i = 0; i < 8; i++){
      if(*str == '\0'){
        done = true;
        break;
      }
      next_chunk = (next_chunk << 8) | *str;
      str++;
    }
    hash_push_int(hash, next_chunk);
  }
}

void hash_init(hash_t* hash){
  *hash = FNV_OFFSET;
}


void hash_push_data(hash_t* hash, const void* data, size_t bytes){
  uint64_t* dp = (uint64_t*)data;
  for(int i = 0; i < bytes / 8; i++, dp++){
    hash_push_int(hash, *dp);
  }
  
  if(bytes % 8 != 0){
    uint64_t extra = 0;
    uint8_t* dp2 = (uint8_t*)dp;
    for(int i = 0; i < bytes % 8; i++, dp2++){
      extra = (extra << 8) | *dp2;
    }
    hash_push_int(hash, extra);
  }
}

hash_t hash_string(const char* input){
  hash_t h = FNV_OFFSET;
  hash_push_string(&h, input);
  return (h < 2)? 2 : h;
}

hash_t hash_int(int input){
  hash_t h = FNV_OFFSET + input * FNV_PRIME;
  return (h < 2)? 2 : h;
}