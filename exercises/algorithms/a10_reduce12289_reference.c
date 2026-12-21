#include "algorithms.h"

// NOT CONSTANT TIME: the operator % on a secret value.
uint16_t ex_reduce12289_not_constant_time(uint32_t x) {
    return (uint16_t) (x % EX_Q12289);
}
