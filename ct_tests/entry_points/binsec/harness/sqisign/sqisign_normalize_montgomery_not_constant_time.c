

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#include "ctw_sqisign.h"




                uint32_t sq_a[22] = {0};

                uint32_t sq_p[44] = {0};


int main(){
	uint8_t ct_result = ctw_sqisign_normalize_montgomery_not_constant_time(sq_a, sq_p);
	exit(ct_result);
}

