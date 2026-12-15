

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#include "ctw_sqisign.h"




                uint32_t sq_a[22] = {0};


int main(){
	uint8_t ct_result = ctw_sqisign_curve_is_valid_not_constant_time(sq_a);
	exit(ct_result);
}

