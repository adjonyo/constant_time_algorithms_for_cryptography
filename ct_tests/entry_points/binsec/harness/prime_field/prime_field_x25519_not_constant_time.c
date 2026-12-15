

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#include "src/prime_field/prime_field.h"




                uint8_t output[32] = {0};

                uint8_t scalar[32] = {0};

                uint8_t point[32] = {0};


int main(){
	uint8_t ct_result = prime_field_x25519_not_constant_time(output, scalar, point);
	exit(ct_result);
}

