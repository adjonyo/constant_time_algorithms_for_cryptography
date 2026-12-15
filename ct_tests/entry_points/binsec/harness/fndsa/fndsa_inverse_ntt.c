

    #include <stdio.h>
    #include <stdlib.h>
    #include <string.h>
    #include <stdint.h>
    #include <ctype.h>

    #include "src/fndsa/fndsa.h"
#include "src/fndsa/fndsa_fft.h"
#include "ctw_fndsa.h"

    #define N 512
#define SK_LEN 1281
#define SIG_LEN 666
#define PK_LEN 897
#define SEED_LEN 32



                    uint16_t pa[N] = {0};


    int main(){
    	uint8_t ct_result = ctw_fndsa_inverse_ntt(pa);
    	exit(ct_result);
    }

