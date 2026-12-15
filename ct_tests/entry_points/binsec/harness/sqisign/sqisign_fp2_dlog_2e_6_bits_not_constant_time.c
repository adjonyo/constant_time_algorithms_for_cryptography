

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#include "ctw_sqisign.h"




                uint32_t sq_scalar[11] = {0};

                uint32_t sq_secret[11] = {0};


int main(){
	uint8_t ct_result = ctw_sqisign_fp2_dlog_2e_6_bits_not_constant_time(sq_scalar, sq_secret);
	exit(ct_result);
}

