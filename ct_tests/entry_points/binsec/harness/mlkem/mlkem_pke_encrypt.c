

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#include "ctw_mlkem.h"




                uint8_t message[32] = {0};

                uint8_t randomness[32] = {0};


int main(){
	uint8_t ct_result = ctw_mlkem_pke_encrypt(message, randomness);
	exit(ct_result);
}

