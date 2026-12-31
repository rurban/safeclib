/* u8len_s: any terminated str; the byte-length, NULL is 0. */
#include "verify.h"
#include "extu8/u8nlen_s.c"
#include "extu8/u8len_s.c"

int main(void) {
    char8_t str[4];
    bool null = NONDET_BOOL(false);
    size_t len;

    NONDET_ARRAY(str, "\xc3\xa4");
    ASSUME(str[3] == '\0');

    if (null) {
        assert(u8len_s(NULL) == 0);
        return 0;
    }
    for (len = 0; str[len]; len++)
        ;
    assert(u8len_s(str) == len);
    return 0;
}
