

    #include <stdio.h>
    #include <stdlib.h>
    #include <string.h>
    #include <stdint.h>
    #include <ctype.h>

    #include "src/bike/bike.h"
#include "ctw_bike.h"

    #define WORDS 193
#define BLOCK_BYTES 1541
#define D 71
#define T 134
#define PK_BYTES 1541
#define SK_BYTES 5223
#define CT_BYTES 1573



                    uint64_t pa[WORDS] = {0};

                    uint32_t sidx[T] = {0};


    int main(){
    	uint8_t ct_result = ctw_bike_polynomial_set_bits_not_constant_time(pa, sidx);
    	exit(ct_result);
    }

