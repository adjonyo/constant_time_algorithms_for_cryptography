

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#include "ctw_lattice.h"




                uint8_t message[32] = {0};

                int16_t a[256] = {0};


int main(){
	uint8_t ct_result = ctw_lattice_polynomial_to_message_not_constant_time(message, a);
	exit(ct_result);
}

