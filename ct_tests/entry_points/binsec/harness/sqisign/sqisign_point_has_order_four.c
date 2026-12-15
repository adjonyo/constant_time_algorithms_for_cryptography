

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#include "ctw_sqisign.h"




                uint32_t sq_p[44] = {0};

                uint32_t sq_curve[44] = {0};


int main(){
	uint8_t ct_result = ctw_sqisign_point_has_order_four(sq_p, sq_curve);
	exit(ct_result);
}

