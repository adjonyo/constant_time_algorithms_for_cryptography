

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#include "ctw_binary_vector_space.h"




                uint32_t rejection_words[32] = {0};


int main(){
	int16_t ct_result = ctw_binary_vector_space_fixed_weight_support_by_rejection_not_constant_time(rejection_words);
	exit(ct_result);
}

