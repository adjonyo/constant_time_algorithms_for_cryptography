

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#include "src/utils/utils.h"

#define LEN 32



                uint8_t a[LEN] = {0};

                uint8_t b[LEN] = {0};

                uint16_t len =  LEN;


int main(){
	int8_t ct_result = utils_memcmp_not_constant_time(a, b, len);
	exit(ct_result);
}

