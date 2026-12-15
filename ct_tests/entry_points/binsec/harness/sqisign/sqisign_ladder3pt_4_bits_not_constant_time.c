

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#include "ctw_sqisign.h"




                uint32_t sq_r[44] = {0};

                uint32_t sq_scalar[11] = {0};


int main(){
	uint8_t ct_result = ctw_sqisign_ladder3pt_4_bits_not_constant_time(sq_r, sq_scalar);
	exit(ct_result);
}

