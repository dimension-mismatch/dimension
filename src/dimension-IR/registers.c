#include <dimension-IR/registers.h>
#include <constructs.h>


void register_file_init(register_file_t* rf){
  rf->count = 0;
  init_hash_table(&rf->name_table);
  rf->argument_count = 0;
}

void register_file_push(register_file_t *rf){
  rf->count++;
}

void register_file_push_named(register_file_t *rf, int name){
  hash_int_value(&rf->name_table, name, rf->count);
  register_file_push(rf);
}

void destroy_register_file(register_file_t* rf){
  destroy_int_hash_table(&rf->name_table);
  rf->count = 0;
}