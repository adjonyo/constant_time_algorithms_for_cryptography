

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#include "src/binary_vector_space/binary_vector_space.h"




                uint8_t matrix8[6] = {0};

                uint8_t number_of_rows =  6;


int main(){
	int16_t ct_result = binary_vector_space_to_reduced_row_echelon_form_uint8_t(matrix8, number_of_rows);
	exit(ct_result);
}

