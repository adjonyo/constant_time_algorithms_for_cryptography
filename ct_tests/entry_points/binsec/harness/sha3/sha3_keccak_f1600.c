

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#include "src/sha3/sha3.h"




                uint64_t state[25] = {0};


int main(){
	sha3_keccak_f1600(state);
	exit(0);
}

