

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#include "ctw_classic_mceliece.h"




                uint8_t cbits[5888] = {0};

                uint8_t rnd[16384] = {0};


int main(){
	uint8_t ct_result = ctw_classic_mceliece_control_bits_not_constant_time(cbits, rnd);
	exit(ct_result);
}

