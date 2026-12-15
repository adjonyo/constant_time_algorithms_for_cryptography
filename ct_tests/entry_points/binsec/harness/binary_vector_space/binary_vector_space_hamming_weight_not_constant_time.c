

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#include "src/binary_vector_space/binary_vector_space.h"




                uint8_t vector[8] = {0};

                uint32_t length =  64;


int main(){
	uint32_t ct_result = binary_vector_space_hamming_weight_not_constant_time(vector, length);
	exit(ct_result);
}

