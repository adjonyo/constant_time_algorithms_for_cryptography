

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#include "ctw_classic_mceliece.h"




                uint8_t ct[96] = {0};

                uint8_t ss[32] = {0};

                uint8_t rnd[256] = {0};


int main(){
	uint8_t ct_result = ctw_classic_mceliece_encapsulate_not_constant_time(ct, ss, rnd);
	exit(ct_result);
}

