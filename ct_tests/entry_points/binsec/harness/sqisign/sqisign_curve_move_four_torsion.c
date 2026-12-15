

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#include "ctw_sqisign.h"




                uint32_t sq_curve[44] = {0};

                uint32_t sq_p[44] = {0};

                uint32_t sq_q[44] = {0};

                uint32_t sq_r[44] = {0};


int main(){
	uint8_t ct_result = ctw_sqisign_curve_move_four_torsion(sq_curve, sq_p, sq_q, sq_r);
	exit(ct_result);
}

