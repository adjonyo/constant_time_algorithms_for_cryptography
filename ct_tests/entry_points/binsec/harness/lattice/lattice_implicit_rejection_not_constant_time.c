

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#include "src/lattice/lattice.h"




                uint8_t shared_secret[32] = {0};

                uint8_t rejection_secret[32] = {0};

                uint8_t ciphertext[768] = {0};

                uint8_t reencrypted[768] = {0};

                uint16_t ciphertext_byte_size =  768;


int main(){
	uint8_t ct_result = lattice_implicit_rejection_not_constant_time(shared_secret, rejection_secret, ciphertext, reencrypted, ciphertext_byte_size);
	exit(ct_result);
}

