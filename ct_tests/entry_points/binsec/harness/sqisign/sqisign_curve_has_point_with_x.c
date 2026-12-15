

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#include "ctw_sqisign.h"




                uint32_t sq_curve[44] = {0};

                uint32_t sq_a[22] = {0};


int main(){
	uint8_t ct_result = ctw_sqisign_curve_has_point_with_x(sq_curve, sq_a);
	exit(ct_result);
}

