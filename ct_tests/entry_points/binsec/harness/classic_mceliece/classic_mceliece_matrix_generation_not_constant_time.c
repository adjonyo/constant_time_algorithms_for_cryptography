

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#include "ctw_classic_mceliece.h"




                uint8_t rndg[128] = {0};

                uint8_t rndpi[16384] = {0};


int main(){
	uint8_t ct_result = ctw_classic_mceliece_matrix_generation_not_constant_time(rndg, rndpi);
	exit(ct_result);
}

