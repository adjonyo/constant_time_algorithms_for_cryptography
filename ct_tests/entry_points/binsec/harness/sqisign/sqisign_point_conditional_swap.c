

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#include "ctw_sqisign.h"




                uint32_t sq_p[44] = {0};

                uint32_t sq_q[44] = {0};

                uint32_t sq_bit = 1;


int main(){
	uint8_t ct_result = ctw_sqisign_point_conditional_swap(sq_p, sq_q, sq_bit);
	exit(ct_result);
}

