

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#include "src/utils/utils.h"




                uint32_t a = 1;

                uint32_t b = 1;

                uint32_t bit = 1;


int main(){
	uint32_t ct_result = utils_select_uint32_t_not_constant_time(a, b, bit);
	exit(ct_result);
}

