
#include <comparison/comparison.h>

#include <string.h>
#include <builtins.h>

bool dimension_array_compare(dimension_array_t* a, dimension_array_t* b){
    if(a->dimension_count != b->dimension_count) return false;

    for(int i = 0; i < a->dimension_count; i++){
        if(!expression_compare(a->dimensions + i, b->dimensions + i)) return false;
    }
    return true;
}

bool type_identifier_compare(type_identifier_t* a, type_identifier_t* b){
    if(a->hash != b->hash) return false;
    
    if(a->type != b->type) return false;

    if(!dimension_array_compare(&a->dimensions, &b->dimensions)) return false;

    if(a->type == TYPE_ID_RAW_BITS){
        return expression_compare(&a->size, &b->size);
    }
    if(a->type == TYPE_ID_PARAM){
        return a->read_var_id == b->read_var_id;
    }
    if(a->type == TYPE_ID_VECTOR){
        if(a->component_count != b->component_count) return false;
        for(int i = 0; i < a->component_count; i++){
            if(!type_identifier_compare(a->components + i, b->components + i)) return false;
        }
        return true;
    }

    if(a->type_id != b->type_id) return false;

    for(int i = 0; i < a->exp_count; i++){
        if(!expression_compare(a->exp_args + i, b->exp_args + i)) return false;
    }
    for(int i = 0; i < a->type_count; i++){
        if(!type_identifier_compare(a->type_args + i, b->type_args + i)) return false;
    }

    return true;
}

bool type_identifier_is_raw_unsigned(type_identifier_t* t){
    if(t->dimensions.dimension_count != 0) return false;
    if(t->type != TYPE_ID_RAW_BITS) return false;
    if(t->size.type != EXP_VALUE_LITERAL) return false;
    if(t->size.value_literal.type != VAL_UNSIGNED) return false;
    return t->size.value_literal.u == 8;
}

bool pattern_type_is_raw_unsigned(pattern_type_t* t){
    if(t->dimensions.dimension_count != 0) return false;
    if(t->type != TYPE_ID_RAW_BITS) return false;
    if(t->size->is_param)return false;
    if(t->size->base_value.type != EXP_VALUE_LITERAL) return false;
    if(t->size->base_value.value_literal.type != VAL_UNSIGNED) return false;
    return t->size->base_value.value_literal.u == 8;
}

bool type_identifier_is_field(type_identifier_t* t){
    if(t->dimensions.dimension_count != 0) return false;
    if(t->type != TYPE_ID_CALL) return false;
    return t->type_id == FIELD_T;
}
bool pattern_type_is_field(pattern_type_t* t){
    if(t->dimensions.dimension_count != 0) return false;
    if(t->type != TYPE_ID_CALL) return false;
    return t->type_id == FIELD_T;
}

bool type_identifier_is_type(type_identifier_t* t){
    if(t->dimensions.dimension_count != 0) return false;
    if(t->type != TYPE_ID_CALL) return false;
    return t->type_id == TYPE_T;
}

bool pattern_type_is_type(pattern_type_t* t){
    if(t->dimensions.dimension_count != 0) return false;
    if(t->type != TYPE_ID_CALL) return false;
    return t->type_id == TYPE_T;
}

bool expression_compare(expression_t* a, expression_t* b){
    if(a->hash != b->hash) return false;

    if(a->type != b->type) return false;

    switch(a->type){
        case EXP_FUNCTION_CALL: {
            if(a->function_call.fn_id != b->function_call.fn_id) return false;

            for(int i = 0; i < a->function_call.exp_count; i++){
                if(!expression_compare(a->function_call.exp_args + i, b->function_call.exp_args + i)) return false;
            }

            for(int i = 0; i < a->function_call.type_count; i++){
                if(!type_identifier_compare(a->function_call.type_args + i, b->function_call.type_args + i)) return false;
            }
            return true;
        }
        case EXP_READ_VAR:
        case EXP_FIELD:
            return a->read_var_id == b->read_var_id;
        case EXP_VALUE_LITERAL:
            if(a->value_literal.type != b->value_literal.type) return false;

            switch(a->value_literal.type){
                case VAL_CHAR:
                    return a->value_literal.c == b->value_literal.c;
                case VAL_FLOAT:
                    return a->value_literal.f == b->value_literal.f;
                case VAL_INT:
                    return a->value_literal.i == b->value_literal.i;
                case VAL_UNSIGNED:
                    return a->value_literal.u == b->value_literal.u;
                case VAL_STRING:
                    return !strcmp(a->value_literal.s, b->value_literal.s);
            }
        case EXP_VECTOR:
            if(a->vector.component_count != b->vector.component_count) return false;
            
            for(int i = 0; i < a->vector.component_count; i++){
                if(!expression_compare(a->vector.components + i, b->vector.components + i)) return false;
            }
            return true;
    }
}


bool pattern_variable_compare(pattern_variable_t* a, pattern_variable_t* b){
    if(a->constant_lvl != b->constant_lvl) return false;
    return pattern_type_compare(&a->type, &b->type);
    
}
bool pattern_entry_compare(pattern_entry_t* a, pattern_entry_t* b){
    if(a->type != b->type) return false;
    switch(a->type){
        case PATTERN_IDENTIFIER:
            return a->identifier == b->identifier;
        case PATTERN_TYPE:
            return pattern_type_compare(&a->pattern_type, &b->pattern_type);
        case PATTERN_VARIABLE:
            return pattern_variable_compare(&a->variable, &b->variable);
    }
}

bool pattern_dimension_array_compare(pattern_dimension_array_t* a, pattern_dimension_array_t* b){
    if(a->dimension_count != b->dimension_count) return false;
    for(int i = 0; i < a->dimension_count; i++){
        if(!pattern_value_compare(a->dimensions + i, b->dimensions + i)) return false;
    }
    return true;
}

bool pattern_type_compare(pattern_type_t* a, pattern_type_t* b){
    if(a->hash != b->hash) return false;
    if(a->is_param != b->is_param) return false;
    if(a->type != b->type) return false;

    if(!pattern_dimension_array_compare(&a->dimensions, &b->dimensions)) return false;

    //fully parameterized pattern types need to only have matching dimensions
    if(a->is_param) return true;

    if(a->type == TYPE_ID_RAW_BITS){
        return pattern_value_compare(a->size, b->size);
    }
    if(a->type == TYPE_ID_PARAM){
        if(a->is_param != b->is_param) return false;
        return a->is_param || a->read_var_id == b->read_var_id;
    }
    if(a->type == TYPE_ID_VECTOR){
        if(a->component_count != b->component_count) return false;
        for(int i = 0; i < a->component_count; i++){
            if(pattern_type_compare(a->components + i, b->components + i)) return false;
        }
        return true;
    }


    for(int i = 0; i < a->exp_count; i++){
        if(!pattern_value_compare(a->exp_args + i, b->exp_args + i)) return false;
    }
    for(int i = 0; i < b->type_count; i++){
        if(!pattern_type_compare(a->type_args + i, b->type_args + i)) return false;
    }

    return true;
}

bool pattern_value_compare(pattern_value_t* a, pattern_value_t* b){
    if(a->is_param != b->is_param) return false;

    if(a->is_param){
        return pattern_variable_compare(&a->param, &b->param);
    }
    return expression_compare(&a->base_value, &b->base_value);
}