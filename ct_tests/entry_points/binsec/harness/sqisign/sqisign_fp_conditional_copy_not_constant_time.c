

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#include "ctw_sqisign.h"




                uint32_t sq_a[11] = {0};

                uint32_t sq_b[11] = {0};

                uint32_t sq_bit = 1;


int main(){
	uint8_t ct_result = ctw_sqisign_fp_conditional_copy_not_constant_time(sq_a, sq_b, sq_bit);
	exit(ct_result);
}

