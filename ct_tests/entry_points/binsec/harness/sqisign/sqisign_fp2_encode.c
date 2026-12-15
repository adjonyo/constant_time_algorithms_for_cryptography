

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#include "ctw_sqisign.h"




                uint8_t sq_bytes[82] = {0};

                uint32_t sq_a[22] = {0};


int main(){
	uint8_t ct_result = ctw_sqisign_fp2_encode(sq_bytes, sq_a);
	exit(ct_result);
}

