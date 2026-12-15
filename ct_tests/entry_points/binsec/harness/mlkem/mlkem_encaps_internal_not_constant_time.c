

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#include "ctw_mlkem.h"




                uint8_t shared_secret[32] = {0};

                uint8_t message[32] = {0};


int main(){
	uint8_t ct_result = ctw_mlkem_encaps_internal_not_constant_time(shared_secret, message);
	exit(ct_result);
}

