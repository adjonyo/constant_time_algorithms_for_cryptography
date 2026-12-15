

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



                    uint16_t digits[33] = {0};

                    uint8_t secret_in[25] = {0};

                    uint8_t b =  6;

                    uint16_t digits_len =  33;


    int main(){
    	uint8_t ct_result = slhdsa_base_2b_reference(digits, secret_in, b, digits_len);
    	exit(ct_result);
    }

