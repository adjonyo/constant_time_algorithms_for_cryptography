

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#include "src/utils/utils.h"




                uint8_t table[256] = {0};

                uint16_t table_len =  256;

                uint8_t idx = 1;


int main(){
	uint8_t ct_result = utils_lookup_uint8_t_not_constant_time(table, table_len, idx);
	exit(ct_result);
}

