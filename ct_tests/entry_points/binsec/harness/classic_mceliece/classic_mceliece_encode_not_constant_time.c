

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#include "ctw_classic_mceliece.h"




                uint8_t syndrome[96] = {0};

                uint8_t e[436] = {0};


int main(){
	uint8_t ct_result = ctw_classic_mceliece_encode_not_constant_time(syndrome, e);
	exit(ct_result);
}

