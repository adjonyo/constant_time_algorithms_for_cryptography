

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#include "ctw_mlkem.h"




                uint8_t shared_secret[32] = {0};

                uint8_t key_mask[1152] = {0};

                uint8_t z[32] = {0};


int main(){
	uint8_t ct_result = ctw_mlkem_decaps_internal_not_constant_time_invalid_ciphertext(shared_secret, key_mask, z);
	exit(ct_result);
}

