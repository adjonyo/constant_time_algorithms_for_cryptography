

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#include "ctw_prime_field.h"




                uint32_t a[8] = {0};

                uint8_t bytes[32] = {0};


int main(){
	uint8_t ct_result = ctw_prime_field_from_bytes(a, bytes);
	exit(ct_result);
}

