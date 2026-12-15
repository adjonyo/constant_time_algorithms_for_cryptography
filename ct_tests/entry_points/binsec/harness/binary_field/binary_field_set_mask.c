

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#include "ctw_binary_field.h"




                uint16_t c[2] = {0};

                uint8_t bit = 1;


int main(){
	uint8_t ct_result = ctw_binary_field_set_mask(c, bit);
	exit(ct_result);
}

