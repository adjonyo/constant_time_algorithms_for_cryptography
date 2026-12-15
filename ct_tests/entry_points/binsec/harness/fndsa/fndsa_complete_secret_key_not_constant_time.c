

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



                    int8_t kG[N] = {0};

                    int8_t kf[N] = {0};

                    int8_t kg[N] = {0};

                    int8_t kF[N] = {0};


    int main(){
    	uint8_t ct_result = fndsa_complete_secret_key_not_constant_time(kG, kf, kg, kF);
    	exit(ct_result);
    }

