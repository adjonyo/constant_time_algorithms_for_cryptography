

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#include "src/classic_mceliece/classic_mceliece.h"




                uint8_t e[436] = {0};

                uint8_t rnd[256] = {0};


int main(){
	uint8_t ct_result = classic_mceliece_fixed_weight(e, rnd);
	exit(ct_result);
}

