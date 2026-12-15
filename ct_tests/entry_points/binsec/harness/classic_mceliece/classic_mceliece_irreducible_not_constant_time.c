

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#include "src/classic_mceliece/classic_mceliece.h"




                uint16_t g[64] = {0};

                uint8_t rnd[128] = {0};


int main(){
	uint8_t ct_result = classic_mceliece_irreducible_not_constant_time(g, rnd);
	exit(ct_result);
}

