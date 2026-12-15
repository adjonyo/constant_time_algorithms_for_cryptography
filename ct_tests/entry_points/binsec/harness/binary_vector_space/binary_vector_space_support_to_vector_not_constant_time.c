

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#include "ctw_binary_vector_space.h"




                uint8_t vector[8] = {0};

                uint32_t random_words[8] = {0};


int main(){
	int16_t ct_result = ctw_binary_vector_space_support_to_vector_not_constant_time(vector, random_words);
	exit(ct_result);
}

