

    #include <stdio.h>
    #include <stdlib.h>
    #include <string.h>
    #include <stdint.h>
    #include <ctype.h>

    #include "ctw_slhdsa.h"

    #define N 16
#define WOTS 560
#define XMSS 608
#define HT 13376
#define FORS 3696
#define SIG 17088



                    uint8_t out[N] = {0};

                    uint8_t left[N] = {0};

                    uint8_t right[N] = {0};


    int main(){
    	uint8_t ct_result = ctw_slhdsa_h(out, left, right);
    	exit(ct_result);
    }

