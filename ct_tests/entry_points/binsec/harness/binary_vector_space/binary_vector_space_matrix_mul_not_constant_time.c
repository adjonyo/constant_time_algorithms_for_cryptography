

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#include "ctw_binary_vector_space.h"




                uint16_t matrix[12] = {0};

                uint16_t a[12] = {0};

                uint16_t b[12] = {0};


int main(){
	int16_t ct_result = ctw_binary_vector_space_matrix_mul_not_constant_time(matrix, a, b);
	exit(ct_result);
}

