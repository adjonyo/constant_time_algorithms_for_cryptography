

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#include "src/classic_mceliece/classic_mceliece.h"




                uint16_t locator[65] = {0};

                uint16_t syndromes[128] = {0};


int main(){
	uint8_t ct_result = classic_mceliece_berlekamp_massey_not_constant_time(locator, syndromes);
	exit(ct_result);
}

