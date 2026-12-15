

    #include <stdio.h>
    #include <stdlib.h>
    #include <string.h>
    #include <stdint.h>
    #include <ctype.h>

    #include "src/symmetric/symmetric.h"
#include "ctw_symmetric.h"




                    uint8_t sy_output[64] = {0};

                    size_t sy_output_len =  64;

                    uint8_t sy_key[32] = {0};

                    size_t sy_key_len =  32;

                    uint8_t sy_salt[16] = {0};

                    size_t sy_salt_len =  16;

                    uint8_t sy_info[8] = {0};

                    size_t sy_info_len =  8;


    int main(){
    	uint8_t ct_result = symmetric_hkdf_sha256(sy_output, sy_output_len, sy_key, sy_key_len, sy_salt, sy_salt_len, sy_info, sy_info_len);
    	exit(ct_result);
    }

