

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#include "src/sha3/sha3.h"




                uint8_t digest[64] = {0};

                uint8_t message[64] = {0};

                size_t msg_size =  64;


int main(){
	uint8_t ct_result = sha3_512(digest, message, msg_size);
	exit(ct_result);
}

