

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#include "ctw_sqisign.h"




                uint32_t sq_r[44] = {0};

                uint32_t sq_s[44] = {0};

                uint32_t sq_p[44] = {0};

                uint32_t sq_q[44] = {0};

                uint32_t sq_d[44] = {0};

                uint32_t sq_curve[44] = {0};


int main(){
	uint8_t ct_result = ctw_sqisign_xdbladd(sq_r, sq_s, sq_p, sq_q, sq_d, sq_curve);
	exit(ct_result);
}

