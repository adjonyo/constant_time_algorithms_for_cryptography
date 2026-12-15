

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#include "ctw_polynomial_ring.h"




                int16_t c[256] = {0};

                int16_t a[256] = {0};

                int16_t b[256] = {0};


int main(){
	uint8_t ct_result = ctw_polynomial_ring_mul_schoolbook_not_constant_time(c, a, b);
	exit(ct_result);
}

