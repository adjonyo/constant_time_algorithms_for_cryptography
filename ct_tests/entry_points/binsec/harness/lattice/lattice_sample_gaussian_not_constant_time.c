

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#include "src/lattice/lattice.h"




                uint16_t random_bits = 1;


int main(){
	int16_t ct_result = lattice_sample_gaussian_not_constant_time(random_bits);
	exit(ct_result);
}

