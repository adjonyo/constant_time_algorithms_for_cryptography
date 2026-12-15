

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#include "ctw_lattice.h"




                int16_t a[256] = {0};

                uint8_t message[32] = {0};


int main(){
	uint8_t ct_result = ctw_lattice_message_to_polynomial_not_constant_time(a, message);
	exit(ct_result);
}

