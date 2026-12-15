

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#include "src/utils/utils.h"




                uint16_t a = 1;

                uint16_t b = 1;


int main(){
	int8_t ct_result = utils_is_greater_than_uint16_t_not_constant_time(a, b);
	exit(ct_result);
}

