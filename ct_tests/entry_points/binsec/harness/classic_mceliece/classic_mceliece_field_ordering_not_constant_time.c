

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#include "src/classic_mceliece/classic_mceliece.h"




                uint16_t pi[4096] = {0};

                uint8_t rnd[16384] = {0};


int main(){
	uint8_t ct_result = classic_mceliece_field_ordering_not_constant_time(pi, rnd);
	exit(ct_result);
}

