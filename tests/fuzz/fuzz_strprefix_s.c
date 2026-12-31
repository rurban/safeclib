/* libFuzzer harness for strprefix_s, see fuzz.h.
   SPDX-License-Identifier: MIT */
#include "fuzz.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
#ifndef SAFECLIB_DISABLE_EXTENSIONS
    fuzz_in in = {data, size};
    size_t dsz = fuzz_size(&in, FUZZ_MAX_SIZE);
    size_t ssz = fuzz_size(&in, FUZZ_MAX_SIZE);
    rsize_t dmax = fuzz_dmax(&in, dsz, RSIZE_MAX_STR);
    unsigned mode = fuzz_op(&in, 8);
    char *buf = fuzz_str(&in, dsz, fuzz_bool(&in));
    char *sbuf = fuzz_str(&in, ssz, 1);
    char *orig, *sorig;
    const char *dest = buf;
    const char *src = ssz ? sbuf : "";
    size_t i;
    errno_t rc;

    fuzz_init();
    /* the src prefix: often a prefix of dest */
    if (mode >= 4 && ssz) {
        size_t n = fuzz_index(&in, ssz);
        for (i = 0; i < n && i < dsz; i++)
            sbuf[i] = buf[i];
        sbuf[n] = '\0';
    }
    orig = fuzz_dup(buf, dsz);
    sorig = fuzz_dup(sbuf, ssz);
    if (mode == 0)
        dest = NULL;
    else if (mode == 1)
        src = NULL;

    rc = strprefix_s(dest, dmax, src);

    if (!dest || !src) {
        FUZZ_ASSERT(rc == ESNULLP);
    } else if (dmax == 0) {
        FUZZ_ASSERT(rc == ESZEROL);
    } else if (dmax > RSIZE_MAX_STR) {
        FUZZ_ASSERT(rc == ESLEMAX);
    } else {
        /* src matches the first dmax chars of the string dest */
        size_t dlen = strnlen(dest, dmax);
        size_t slen = strlen(src);
        size_t m = slen < dmax ? slen : dmax;
        int ok = slen && m <= dlen && !memcmp(dest, src, m);
        FUZZ_ASSERT(rc == (ok ? EOK : ESNOTFND));
    }
    FUZZ_ASSERT_UNCHANGED(orig, buf, 0, dsz);
    FUZZ_ASSERT_UNCHANGED(sorig, sbuf, 0, ssz);

    free(sorig);
    free(orig);
    free(sbuf);
    free(buf);
#else
    (void)data;
    (void)size;
#endif
    return 0;
}
