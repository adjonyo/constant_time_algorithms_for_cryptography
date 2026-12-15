

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#include "ctw_sqisign.h"




                uint32_t sq_c[22] = {0};

                uint32_t sq_small = 1;


int main(){
	uint8_t ct_result = ctw_sqisign_fp2_set_small(sq_c, sq_small);
	exit(ct_result);
}

