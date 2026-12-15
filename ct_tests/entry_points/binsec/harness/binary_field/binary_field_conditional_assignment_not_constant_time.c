

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#include "ctw_binary_field.h"




                uint16_t c[2] = {0};

                uint16_t a[2] = {0};

                uint16_t b[2] = {0};

                uint8_t bit_position =  9;


int main(){
	uint8_t ct_result = ctw_binary_field_conditional_assignment_not_constant_time(c, a, b, bit_position);
	exit(ct_result);
}

