

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#include "src/polynomial_ring/polynomial_ring.h"




                int32_t x = 1;


int main(){
	int16_t ct_result = polynomial_ring_montgomery_reduce_not_constant_time(x);
	exit(ct_result);
}

