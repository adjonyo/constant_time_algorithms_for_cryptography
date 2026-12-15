

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#include "src/classic_mceliece/classic_mceliece.h"




                uint16_t a = 1;

                uint16_t b = 1;


int main(){
	uint16_t ct_result = classic_mceliece_gf_multiply(a, b);
	exit(ct_result);
}

