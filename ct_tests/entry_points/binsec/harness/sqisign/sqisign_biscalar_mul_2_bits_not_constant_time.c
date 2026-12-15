

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#include "ctw_sqisign.h"




                uint32_t sq_r[44] = {0};

                uint32_t sq_m[11] = {0};

                uint32_t sq_n[11] = {0};


int main(){
	uint8_t ct_result = ctw_sqisign_biscalar_mul_2_bits_not_constant_time(sq_r, sq_m, sq_n);
	exit(ct_result);
}

