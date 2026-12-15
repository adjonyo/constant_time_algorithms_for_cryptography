

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#include "ctw_lattice.h"




                uint16_t x = 1;

                uint8_t d =  4;


int main(){
	uint16_t ct_result = ctw_lattice_compress_not_constant_time(x, d);
	exit(ct_result);
}

