

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#include "src/classic_mceliece/classic_mceliece.h"




                uint64_t values[64] = {0};

                uint16_t len =  64;


int main(){
	uint8_t ct_result = classic_mceliece_sort_not_constant_time(values, len);
	exit(ct_result);
}

