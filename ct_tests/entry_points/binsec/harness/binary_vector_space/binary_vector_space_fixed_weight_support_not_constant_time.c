

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#include "src/binary_vector_space/binary_vector_space.h"




                uint32_t support[8] = {0};

                uint16_t weight =  8;

                uint32_t length =  64;

                uint32_t random_words[8] = {0};


int main(){
	int16_t ct_result = binary_vector_space_fixed_weight_support_not_constant_time(support, weight, length, random_words);
	exit(ct_result);
}

