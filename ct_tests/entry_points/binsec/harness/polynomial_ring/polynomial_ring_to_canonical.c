

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#include "ctw_polynomial_ring.h"




                int16_t a[256] = {0};


int main(){
	uint8_t ct_result = ctw_polynomial_ring_to_canonical(a);
	exit(ct_result);
}

