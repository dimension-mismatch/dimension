#include <comparison/match.h>
#include <comparison/comparison.h>

#include <construct_utils.h>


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
bool test_pattern_type(pattern_type_t *test, type_identifier_t *subject){
    if(test->is_param) return true;
    if(test->type != subject->type) return false;
    if(!test_pattern_dimension_array(&test->dimensions, &subject->dimensions)) return false;

    if(test->type == TYPE_ID_RAW_BITS){
        return test_pattern_value(test->size, &subject->size);
    }

    if(test->type == TYPE_ID_VECTOR){
        if(test->component_count != subject->component_count) return false;
        for(int i = 0; i < test->component_count; i++){
            //Do we need to check const level here?
            if(!test_pattern_type(test->components + i, subject->components + i)) return false;
        }
        return true;
    }
    if(test->type_id != subject->type_id) return false;
    

  

    for(int i = 0; i < test->exp_count; i++){
        if(!test_pattern_value(test->exp_args + i, subject->exp_args + i)) return false;
    }
    
    for(int i = 0; i < test->type_count; i++){
        if(!test_pattern_type(test->type_args + i, subject->type_args + i)) return false;
    }

    return true;
} 

bool compatible_const_levels(const_lvl_t slot, const_lvl_t input){
  return (slot == CL_CONST) || input == slot;
}


bool test_pattern_variable(pattern_variable_t* test, type_identifier_t* subject_return_type, const_lvl_t subject_const_lvl){
    if(!compatible_const_levels(test->constant_lvl, subject_const_lvl)) return false;
    return test_pattern_type(&test->type, subject_return_type);
}