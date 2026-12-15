

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#include "ctw_prime_field.h"




                uint8_t bytes[32] = {0};

                uint32_t a[8] = {0};


int main(){
	uint8_t ct_result = ctw_prime_field_to_bytes(bytes, a);
	exit(ct_result);
}

