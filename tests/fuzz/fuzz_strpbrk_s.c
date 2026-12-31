/* libFuzzer harness for strpbrk_s, see fuzz.h.
   SPDX-License-Identifier: MIT */
#include "fuzz.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
#ifndef SAFECLIB_DISABLE_EXTENSIONS
    fuzz_in in = {data, size};
    size_t dsz = fuzz_size(&in, FUZZ_MAX_SIZE);
    size_t ssz = fuzz_size(&in, 16);
    rsize_t dmax = fuzz_dmax(&in, dsz, RSIZE_MAX_STR);
    rsize_t slen = fuzz_dmax(&in, ssz, RSIZE_MAX_STR);
    unsigned mode = fuzz_op(&in, 8);
    char *buf = fuzz_str(&in, dsz, fuzz_bool(&in));
    char *sbuf = fuzz_str(&in, ssz, fuzz_bool(&in));
    char *orig = fuzz_dup(buf, dsz);
    char *sorig = fuzz_dup(sbuf, ssz);
    char *dest = buf;
    char *src = sbuf;
    char *first = buf;
    char **firstp = &first;
    errno_t rc;

    fuzz_init();
    if (mode == 0)
        dest = NULL;
    else if (mode == 1)
        src = NULL;
    else if (mode == 2)
        firstp = NULL;

    rc = strpbrk_s(dest, dmax, src, slen, firstp);

    if (!firstp) {
        FUZZ_ASSERT(rc == ESNULLP);
    } else if (!dest || !src) {
        FUZZ_ASSERT(rc == ESNULLP);
        FUZZ_ASSERT(first == NULL);
    } else if (dmax == 0) {
        FUZZ_ASSERT(rc == ESZEROL);
        FUZZ_ASSERT(first == NULL);
    } else if (dmax > RSIZE_MAX_STR || slen > RSIZE_MAX_STR) {
        FUZZ_ASSERT(rc == ESLEMAX);
        FUZZ_ASSERT(first == NULL);
    } else if (slen == 0) {
        FUZZ_ASSERT(rc == ESZEROL);
        FUZZ_ASSERT(first == NULL);
    } else {
        /* libc strpbrk on terminated copies */
        size_t dlen = strnlen(dest, dmax);
        size_t sl = strnlen(src, slen);
        char *d = (char *)malloc(dlen + 1);
        char *s = (char *)malloc(sl + 1);
        char *p;
        memcpy(d, dest, dlen);
        d[dlen] = '\0';
        memcpy(s, src, sl);
        s[sl] = '\0';
        p = strpbrk(d, s);
        FUZZ_ASSERT(rc == (p ? EOK : ESNOTFND));
        FUZZ_ASSERT(first == (p ? dest + (p - d) : NULL));
        free(s);
        free(d);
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
