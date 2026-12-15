

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#include "ctw_binary_vector_space.h"




                uint16_t u[3] = {0};

                uint16_t w[3] = {0};


int main(){
	int16_t ct_result = ctw_binary_vector_space_zassenhaus_not_constant_time(u, w);
	exit(ct_result);
}

