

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



                    uint8_t hout[32] = {0};

                    uint8_t kmsg[32] = {0};

                    uint8_t hct[CT_BYTES] = {0};


    int main(){
    	uint8_t ct_result = bike_hash_k(hout, kmsg, hct);
    	exit(ct_result);
    }

