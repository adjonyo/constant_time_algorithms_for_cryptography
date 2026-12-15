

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



                    uint64_t wproduct[2] = {0};

                    uint64_t wa = 1;

                    uint64_t wb = 1;


    int main(){
    	uint8_t ct_result = bike_word_multiply_not_constant_time(wproduct, wa, wb);
    	exit(ct_result);
    }

