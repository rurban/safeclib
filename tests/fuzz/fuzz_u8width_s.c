/* libFuzzer harness for u8width_s, see fuzz.h. The str may be unterminated
   or end in a truncated sequence: it must not be read past smax. The width
   is checked to be 0 for an empty string, at most the number of code
   points, and exactly the number of bytes minus the CR LF pairs for ASCII.
   SPDX-License-Identifier: MIT */
#include "fuzz_u8b.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
#ifdef SAFECLIB_ENABLE_U8
    fuzz_in in = {data, size};
    size_t ssz = fuzz_size(&in, FUZZ_MAX_SIZE);
    rsize_t smax = fuzz_dmax(&in, ssz, RSIZE_MAX_STR);
    const int nullstr = fuzz_op(&in, 16) == 0;
    char8_t *buf = u8b_str(&in, ssz, fuzz_bool(&in));
    char8_t *orig = (char8_t *)fuzz_dup(buf, ssz);
    rsize_t w;

    fuzz_init();
    w = u8width_s(nullstr ? NULL : buf, smax);

    FUZZ_ASSERT(!memcmp(buf, orig, ssz));
    if (nullstr || smax == 0 || smax > RSIZE_MAX_STR) {
        FUZZ_ASSERT(w == 0);
    } else {
        const size_t len = strnlen((const char *)buf, smax);
        size_t i, crlf = 0;
        int ascii = 1;
        uint32_t cp;
        for (i = 0; i < len; i++) {
            if (buf[i] >= 0x80)
                ascii = 0;
            if (i && buf[i - 1] == '\r' && buf[i] == '\n')
                crlf++;
        }
        if (!len) {
            FUZZ_ASSERT(w == 0);
        } else if (ascii) {
            FUZZ_ASSERT(w == len - crlf);
        } else {
            /* at most one grapheme per code point or illegal byte */
            size_t units = 0;
            for (i = 0; i < len; i++) {
                const int l = u8b_dec(buf + i, len - i, &cp);
                units++;
                if (l)
                    i += (size_t)l - 1;
            }
            FUZZ_ASSERT(w <= units);
            /* a valid first code point starts a grapheme */
            if (u8b_dec(buf, len, &cp))
                FUZZ_ASSERT(w >= 1);
        }
    }

    free(orig);
    free(buf);
#else
    (void)data;
    (void)size;
#endif
    return 0;
}
