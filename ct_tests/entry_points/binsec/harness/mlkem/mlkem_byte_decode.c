

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#include "ctw_mlkem.h"




                int16_t a[256] = {0};

                uint8_t bytes[384] = {0};


int main(){
	uint8_t ct_result = ctw_mlkem_byte_decode(a, bytes);
	exit(ct_result);
}

