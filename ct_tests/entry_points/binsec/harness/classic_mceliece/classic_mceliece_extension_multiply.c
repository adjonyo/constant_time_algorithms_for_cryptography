

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#include "src/classic_mceliece/classic_mceliece.h"




                uint16_t out[64] = {0};

                uint16_t a[64] = {0};

                uint16_t b[64] = {0};


int main(){
	uint8_t ct_result = classic_mceliece_extension_multiply(out, a, b);
	exit(ct_result);
}

