

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#include "ctw_classic_mceliece.h"




                uint16_t a = 1;


int main(){
	uint16_t ct_result = ctw_classic_mceliece_gf_inverse_not_constant_time(a);
	exit(ct_result);
}

