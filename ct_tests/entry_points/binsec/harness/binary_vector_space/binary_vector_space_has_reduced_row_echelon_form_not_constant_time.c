

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#include "ctw_binary_vector_space.h"




                uint16_t matrix[12] = {0};


int main(){
	int16_t ct_result = ctw_binary_vector_space_has_reduced_row_echelon_form_not_constant_time(matrix);
	exit(ct_result);
}

