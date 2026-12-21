// A12: the function against its reference, on valid tags and on tags which differ in one bit, at each position
#include <string.h>
#include "test_common.h"
#include "../algorithms.h"
#include "../../common/toy.h"

int main(void) {
    uint8_t enc_key[16], mac_key[16], plain[48], cipher[48], tag[16], out_a[48], out_b[48], zero[48] = {0};
    for (int t = 0; t < 2000; t++) {
        uint16_t len = (uint16_t) (test_random() % 49);
        test_random_bytes(enc_key, 16); test_random_bytes(mac_key, 16); test_random_bytes(plain, 48);
        ex_toy_stream(cipher, len, enc_key);
        for (uint16_t i = 0; i < len; i++) cipher[i] ^= plain[i];
        ex_toy_mac(tag, mac_key, cipher, len);
        memset(out_a, 0xAA, 48); memset(out_b, 0xAA, 48);
        CHECK(ex_aead_decrypt(out_a, enc_key, mac_key, cipher, len, tag) == 1);
        CHECK(ex_aead_decrypt_not_constant_time(out_b, enc_key, mac_key, cipher, len, tag) == 1);
        CHECK(memcmp(out_a, plain, len) == 0 && memcmp(out_a, out_b, 48) == 0);
        tag[t % 16] ^= (uint8_t) (1u << (t % 8));       // one wrong bit
        memset(out_a, 0xAA, 48); memset(out_b, 0xAA, 48);
        CHECK(ex_aead_decrypt(out_a, enc_key, mac_key, cipher, len, tag) == 0);
        CHECK(ex_aead_decrypt_not_constant_time(out_b, enc_key, mac_key, cipher, len, tag) == 0);
        CHECK(memcmp(out_a, zero, len) == 0 && memcmp(out_a, out_b, 48) == 0);   // no plaintext is released
    }
    return test_result("test_a12_aead_decrypt");
}
