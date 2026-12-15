

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#include "ctw_lattice.h"




                int16_t a[256] = {0};

                uint8_t random_bytes[192] = {0};


int main(){
	uint8_t ct_result = ctw_lattice_sample_centered_binomial_eta3_not_constant_time(a, random_bytes);
	exit(ct_result);
}

