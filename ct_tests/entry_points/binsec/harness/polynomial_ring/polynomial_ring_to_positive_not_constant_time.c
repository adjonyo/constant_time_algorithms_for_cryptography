

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#include "src/polynomial_ring/polynomial_ring.h"




                int16_t y = 1;


int main(){
	int16_t ct_result = polynomial_ring_to_positive_not_constant_time(y);
	exit(ct_result);
}

