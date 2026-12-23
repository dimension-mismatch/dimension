#include <comparison/match.h>
#include <comparison/comparison.h>




bool test_pattern_value(pattern_value_t* test, expression_t* subject){
    if(test->is_param){
        return compatible_const_levels(test->param.constant_lvl, subject->const_lvl);
    }
    return expression_compare(&test->base_value, subject);
}

bool test_pattern_dimension_array(pattern_dimension_array_t* test, dimension_array_t* subject){
    //TODO: multiplicity
    if(test->dimension_count != subject->dimension_count) return false;
    for(int i = 0; i < test->dimension_count; i++){
        if(!test_pattern_value(test->dimensions + i, subject->dimensions + i)) return false;
    }
    return true;
}

bool test_param_type_dimension_array(pattern_dimension_array_t* test, dimension_array_t* subject){
    if(test->dimension_count > subject->dimension_count) return false;
    for(int i = 0; i < test->dimension_count; i++){
        if(!test_pattern_value(test->dimensions + i, subject->dimensions + i)){
            return false;
        }
    }
    return true;
}

bool test_pattern_type(pattern_type_t *test, type_identifier_t *subject){
    if(test->type == TYPE_ID_PARAM && test->is_param){
        if(!test_param_type_dimension_array(&test->dimensions, &subject->dimensions)) return false;
        return true;
    }
    if(test->type != subject->type) return false;
    if(!test_pattern_dimension_array(&test->dimensions, &subject->dimensions)) return false;
    switch(test->type){
        case TYPE_ID_RAW_BITS:
            return test_pattern_value(test->size, &subject->size);
        case TYPE_ID_VECTOR:
            if(test->component_count != subject->component_count) return false;
            for(int i = 0; i < test->component_count; i++){
                //Do we need to check const level here?
                if(!test_pattern_type(test->components + i, subject->components + i)) return false;
            }
            return true;
        case TYPE_ID_CALL:
            if(test->type_id != subject->type_id) return false;
            for(int i = 0; i < test->exp_count; i++){
                if(!test_pattern_value(test->exp_args + i, subject->exp_args + i)) return false;
            }
            
            for(int i = 0; i < test->type_count; i++){
                if(!test_pattern_type(test->type_args + i, subject->type_args + i)) return false;
            }

            return true;
        case TYPE_ID_PARAM:
            return test->read_var_id == subject->read_var_id;
    }
} 

bool compatible_const_levels(const_lvl_t slot, const_lvl_t input){
  return (slot == CL_CONST) || input == slot;
}


bool test_pattern_variable(pattern_variable_t* test, type_identifier_t* subject_return_type, const_lvl_t subject_const_lvl){
    //we should still match even if const levels don't match
    //Const level cannot be used to distinguish two functions,
    //this allows for better error messages when they don't match

    //if(!compatible_const_levels(test->constant_lvl, subject_const_lvl)) return false;
    return test_pattern_type(&test->type, subject_return_type);
}