

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#include "ctw_classic_mceliece.h"




                uint8_t sk[6492] = {0};

                uint8_t seed[32] = {0};


int main(){
	uint8_t ct_result = ctw_classic_mceliece_keygen_not_constant_time(sk, seed);
	exit(ct_result);
}

