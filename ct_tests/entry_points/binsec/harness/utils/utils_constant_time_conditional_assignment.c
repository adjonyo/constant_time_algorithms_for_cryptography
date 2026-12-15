

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#include "src/utils/utils.h"




                uint8_t a = 1;

                uint8_t b = 1;

                uint8_t c = 1;

                uint8_t j =  3;


int main(){
	int8_t ct_result = utils_constant_time_conditional_assignment(a, b, c, j);
	exit(ct_result);
}

