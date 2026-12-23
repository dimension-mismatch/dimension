#include <hash_table/construct_hashing.h>
#include <hash_table/hash_table.h>

void hash_expression(expression_t* exp){
    hash_t* hash = &exp->hash;
    hash_init(hash);
    hash_push_int(hash, exp->type);
    switch(exp->type){
        case EXP_FUNCTION_CALL:
            hash_push_int(hash, exp->function_call.fn_id);
            for(int i = 0; i < exp->function_call.exp_count; i++){
                hash_push_int(hash, exp->function_call.exp_args[i].hash);
            }
            for(int i = 0; i < exp->function_call.type_count; i++){
                hash_push_int(hash, exp->function_call.type_args[i].hash);
            }
            break;
        case EXP_READ_VAR:
        case EXP_FIELD:
            hash_push_int(hash, exp->read_var_id);
            break;
        case EXP_VALUE_LITERAL:
            switch(exp->value_literal.type){
                case VAL_CHAR:
                    hash_push_int(hash, exp->value_literal.c);
                    break;
                case VAL_FLOAT:
                    hash_push_int(hash, exp->value_literal.f);
                    break;
                case VAL_INT:
                    hash_push_int(hash, exp->value_literal.i);
                    break;
                case VAL_UNSIGNED:
                    hash_push_int(hash, exp->value_literal.u);
                    break;
                case VAL_STRING:
                    hash_push_string(hash, exp->value_literal.s);
                    break;
            }
            break;
        case EXP_VECTOR:
            for(int i = 0; i < exp->vector.component_count; i++){
                hash_push_int(hash, exp->vector.components[i].hash);
            }
            break;
    }
}

void hash_type_identifier(type_identifier_t* type){
    hash_t* hash = &type->hash;
    hash_init(hash);
    hash_push_int(hash, type->type);
    for(int i = 0; i < type->dimensions.dimension_count; i++){
        hash_push_int(hash, type->dimensions.dimensions[i].hash);
    }
    
    switch(type->type){
        case TYPE_ID_CALL:
            hash_push_int(hash, type->type_id);
            for(int i = 0; i < type->exp_count; i++){
                hash_push_int(hash, type->exp_args[i].hash);
            }
            for(int i = 0; i < type->type_count; i++){
                hash_push_int(hash, type->type_args[i].hash);
            }
            break;
        case TYPE_ID_RAW_BITS:
            hash_push_int(hash, type->size.hash);
            break;
        case TYPE_ID_VECTOR:
            for(int i = 0; i < type->component_count; i++){
                hash_push_int(hash, type->components[i].hash);
            }
            break;
        case TYPE_ID_PARAM:
            hash_push_int(hash, type->read_var_id);
            break;
    }
}



void hash_push_pattern_value(hash_t* h, pattern_value_t* pval){
    hash_push_int(h, pval->is_param);
    if(pval->is_param){
        hash_push_int(h, pval->param.type.hash);
    }
    else{
        hash_push_int(h, pval->base_value.hash);
    }
}

void hash_push_pattern_dimension_array(hash_t* h, pattern_dimension_array_t* array){
    for(int i = 0; i < array->dimension_count; i++){
        hash_push_pattern_value(h, array->dimensions + i);
    }
}

void hash_pattern_type(pattern_type_t* type){
    hash_t* hash = &type->hash;
    hash_init(hash);
    hash_push_pattern_dimension_array(hash, &type->dimensions);
    hash_push_int(hash, type->is_param);
    if(type->is_param) return;

    hash_push_int(hash, type->type);
    switch(type->type){
        case TYPE_ID_CALL:
            for(int i = 0; i < type->exp_count; i++){
                hash_push_pattern_value(hash, type->exp_args + i);
            }
            for(int i = 0; i < type->type_count; i++){
                hash_push_int(hash, type->type_args[i].hash);
            }
            break;
        case TYPE_ID_RAW_BITS:
            hash_push_pattern_value(hash, type->size);
            break;
        case TYPE_ID_VECTOR:
            for(int i = 0; i < type->component_count; i++){
                hash_push_int(hash, type->components[i].hash);
            }
            break;
        case TYPE_ID_PARAM:
            if(!type->is_param) hash_push_int(hash, type->read_var_id);
        
    }
}

hash_t type_unique_ish_id(type_identifier_t* type){
    switch(type->type){
        case TYPE_ID_RAW_BITS:
            return hash_int(-1);
        case TYPE_ID_CALL:
            return hash_int(type->type_id);
        case TYPE_ID_VECTOR: {
            hash_t r;
            for(int i = 0; i < type->component_count; i++){
                hash_push_int(&r, type_unique_ish_id(type->components + i));
            }
            return r;
        }
        case TYPE_ID_PARAM:
            return hash_int(-2);
    }
}

hash_t pattern_type_unique_ish_id(pattern_type_t* type){
    switch(type->type){
        case TYPE_ID_RAW_BITS:
            return hash_int(-1);
        case TYPE_ID_CALL:
            return hash_int(type->type_id);
        case TYPE_ID_VECTOR: {
            hash_t r;
            for(int i = 0; i < type->component_count; i++){
                hash_push_int(&r, pattern_type_unique_ish_id(type->components + i));
            }
            return r;
        }
        case TYPE_ID_PARAM:
            return hash_int(-2);
    }
}