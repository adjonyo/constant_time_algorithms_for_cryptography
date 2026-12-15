

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#include "src/utils/utils.h"

#define LEN 32



                uint8_t a[LEN] = {0};

                uint16_t len =  LEN;


int main(){
	utils_zero_not_secure(a, len);
	exit(0);
}

