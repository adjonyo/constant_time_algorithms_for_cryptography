

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#include "ctw_prime_field.h"




                uint32_t c[8] = {0};

                uint32_t a[8] = {0};

                uint32_t b[8] = {0};


int main(){
	uint8_t ct_result = ctw_prime_field_p256_montgomery_mul_not_constant_time(c, a, b);
	exit(ct_result);
}

