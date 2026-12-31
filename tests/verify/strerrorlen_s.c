/* strerrorlen_s: the lengths of the safeclib error messages (others need
   the libc strerror). */
#include "verify.h"
#include "str/strerror_s.c"

int main(void) {
    static const size_t lens[] = {8, 14, 19, 24, 17, 12, 16, 19, 13, 9, 10};
    errno_t errnum = NONDET_INT(ESLEMAX);

    ASSUME(errnum >= ESNULLP && errnum <= ESLAST);
    assert(strerrorlen_s(errnum) == lens[errnum - ESNULLP]);
    return 0;
}
