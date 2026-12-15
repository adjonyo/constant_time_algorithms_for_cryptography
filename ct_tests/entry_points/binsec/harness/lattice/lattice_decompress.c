

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#include "src/lattice/lattice.h"




                uint16_t y = 1;

                uint8_t d =  4;


int main(){
	uint16_t ct_result = lattice_decompress(y, d);
	exit(ct_result);
}

