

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



                    uint32_t sweight = 1;


    int main(){
    	uint32_t ct_result = ctw_bike_decoder_threshold_not_constant_time(sweight);
    	exit(ct_result);
    }

