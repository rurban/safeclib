/* libFuzzer harness for strnlen_s, see fuzz.h. Also with a known object
   size of str smaller than smax, which must stop the scan.
   SPDX-License-Identifier: MIT */
#include "fuzz.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    fuzz_in in = {data, size};
    size_t ssz = fuzz_size(&in, FUZZ_MAX_SIZE);
    rsize_t smax = fuzz_dmax(&in, ssz, RSIZE_MAX_STR);
    unsigned mode = fuzz_op(&in, 4);
    char *buf = fuzz_str(&in, ssz, fuzz_bool(&in));
    const char *str = buf;
    rsize_t len, expect;

    fuzz_init();
    /* smax beyond the size of str only for a terminated str */
    if (ssz && smax <= RSIZE_MAX_STR && fuzz_bool(&in)) {
        buf[ssz - 1] = '\0';
        smax += fuzz_size(&in, FUZZ_MAX_SIZE);
    }
    if (mode == 0)
        str = NULL;

    if (mode == 1 && ssz) {
        /* known object size: an unterminated str is not read past it */
        if (smax <= RSIZE_MAX_STR && fuzz_bool(&in))
            buf[ssz - 1] = (char)(fuzz_u8(&in) | 1);
        len = _strnlen_s_chk(str, smax, ssz);
        expect = (smax == 0 || smax > RSIZE_MAX_STR)
                     ? 0
                     : strnlen(str, smax < ssz ? smax : ssz);
    } else {
        len = strnlen_s(str, smax);
        expect = (!str || smax == 0 || smax > RSIZE_MAX_STR)
                     ? 0
                     : strnlen(str, smax < ssz ? smax : ssz);
    }
    FUZZ_ASSERT(len == expect);

    free(buf);
    return 0;
}
