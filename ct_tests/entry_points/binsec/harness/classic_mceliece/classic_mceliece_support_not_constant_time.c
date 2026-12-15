

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#include "src/classic_mceliece/classic_mceliece.h"




                uint16_t alpha[3488] = {0};

                uint8_t cbits[5888] = {0};


int main(){
	uint8_t ct_result = classic_mceliece_support_not_constant_time(alpha, cbits);
	exit(ct_result);
}

