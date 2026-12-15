

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#include "ctw_sqisign.h"




                uint32_t sq_a[11] = {0};

                uint8_t sq_bytes[41] = {0};


int main(){
	uint8_t ct_result = ctw_sqisign_fp_decode(sq_a, sq_bytes);
	exit(ct_result);
}

