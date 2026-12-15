

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#include "ctw_binary_field.h"




                uint16_t c[4] = {0};

                uint16_t a[2] = {0};

                uint16_t b[2] = {0};


int main(){
	uint8_t ct_result = ctw_binary_field_carryless_multiplication_schoolbook_not_constant_time(c, a, b);
	exit(ct_result);
}

