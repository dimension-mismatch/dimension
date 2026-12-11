#include <hash_table/hash_table.h>
#include <hash_table/symbol_table.h>
#include <stdio.h>

int main(){
    hash_table_t table;
    const char* strings[6] = {"hello", "835", "17", "a", "b", "the quick brown fox jumps over the lazy dog"};
    init_hash_table_from_array(&table, strings, 6);

    remove_key_value(&table, "835");
    remove_key_value(&table, "hello");
    remove_key_value(&table, "9");

    int* b = get_value_from_key(&table, "b");
    if(b){
        printf("b : %i\n", *b);
    }
    else{
        printf("\"b\" not in hash table. \n");
    }

    int* k = get_value_from_key(&table, "k");
    if(k){
        printf("k : %i\n", *b);
    }
    else{
        printf("\"k\" not in hash table. \n");
    }

    print_hash_table(&table);

    int_hash_table_t int_table;
    init_hash_table(&int_table);

    hash_int_value(&int_table, 7, 67);
    hash_int_value(&int_table, 8, 68);

    int* i = get_value_from_int(&int_table, 8);
    if(i){
        printf("%i : %i\n", 8, *i);
    }
    else{
        printf("8 not in hash table \n");
    }

    remove_int_value(&int_table, 8);

    i = get_value_from_int(&int_table, 8);
    if(i){
        printf("%i : %i\n", 8, *i);
    }
    else{
        printf("8 not in hash table \n");
    }

    uint8_t test_array[10] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10};
    hash_t hash;
    hash_init(&hash);
    

    hash_push_data(&hash, test_array, sizeof(test_array));
    printf("hash: %lx\n", hash);

    destroy_hash_table(&table);
    destroy_int_hash_table(&int_table);


    symbol_table_t st;
    symbol_table_init(&st);
    symbol_table_add(&st, "hello world");
    symbol_table_add(&st, "string2");
    symbol_table_scope_in(&st);

    symbol_table_add(&st, "b");
    symbol_table_add(&st, "w");
    print_symbol_table(&st);

    symbol_table_scope_out(&st);
    print_symbol_table(&st);

    printf("1 -> %s\n", symbol_table_lookup(&st, 1));


    symbol_table_destroy(&st);

    int_hash_table_t ih;

    init_hash_table(&ih);
    hash_t h = hash_int(7);

    printf("%lx\n", h);
    hash_hash_value(&ih, h, 8);

    printf("%i\n", *get_value_from_hash(&ih, h));
    
    print_hash_table(&ih);
    destroy_hash_table(&ih);
}