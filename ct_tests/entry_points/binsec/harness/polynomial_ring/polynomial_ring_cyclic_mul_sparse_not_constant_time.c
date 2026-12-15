

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#include "ctw_polynomial_ring.h"




                uint64_t p = 1;

                uint8_t positions[5] = {0};


int main(){
	uint64_t ct_result = ctw_polynomial_ring_cyclic_mul_sparse_not_constant_time(p, positions);
	exit(ct_result);
}

