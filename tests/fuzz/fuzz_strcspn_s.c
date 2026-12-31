/* libFuzzer harness for strcspn_s, see fuzz.h.
   SPDX-License-Identifier: MIT */
#include "fuzz.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
#ifndef SAFECLIB_DISABLE_EXTENSIONS
    fuzz_in in = {data, size};
    size_t dsz = fuzz_size(&in, FUZZ_MAX_SIZE);
    size_t ssz = fuzz_size(&in, 8);
    rsize_t dmax = fuzz_dmax(&in, dsz, RSIZE_MAX_STR);
    unsigned mode = fuzz_op(&in, 8);
    unsigned smode = fuzz_op(&in, 8);
    rsize_t slen;
    char *dest = fuzz_str(&in, dsz, fuzz_bool(&in));
    char *sbuf = fuzz_str(&in, ssz, fuzz_bool(&in));
    const char *src = sbuf;
    const char *d = dest;
    rsize_t count = 99;
    rsize_t *countp = &count;
    errno_t rc;

    fuzz_init();
    /* src is read up to slen or its NUL: slen <= ssz, or src terminated */
    if (smode == 0)
        slen = RSIZE_MAX_STR + 1;
    else if (smode == 1)
        slen = ssz + fuzz_size(&in, FUZZ_MAX_SIZE);
    else
        slen = fuzz_index(&in, ssz + 1);
    if (slen > ssz && ssz)
        sbuf[ssz - 1] = '\0';
    if (!ssz)
        src = "";
    if (mode == 0)
        d = NULL;
    else if (mode == 1)
        src = NULL;
    else if (mode == 2)
        countp = NULL;

    rc = strcspn_s(d, dmax, src, slen, countp);

    if (!countp) {
        FUZZ_ASSERT(rc == ESNULLP);
    } else if (!d || !src) {
        FUZZ_ASSERT(rc == ESNULLP && count == 0);
    } else if (dmax == 0 || slen == 0) {
        FUZZ_ASSERT(rc == (dmax > RSIZE_MAX_STR ? ESLEMAX : ESZEROL));
        FUZZ_ASSERT(count == 0);
    } else if (dmax > RSIZE_MAX_STR || slen > RSIZE_MAX_STR) {
        FUZZ_ASSERT(rc == ESLEMAX && count == 0);
    } else {
        /* the dest prefix within dmax without a char of src[0, m) */
        size_t m = strnlen(src, slen);
        size_t i;
        for (i = 0; i < dmax && d[i]; i++)
            if (memchr(src, d[i], m))
                break;
        FUZZ_ASSERT(rc == EOK);
        FUZZ_ASSERT(count == i);
        if (strnlen(d, dmax) < dmax) {
            char *reject = (char *)malloc(m + 1);
            if (!reject)
                abort();
            memcpy(reject, src, m);
            reject[m] = '\0';
            FUZZ_ASSERT(count == strcspn(d, reject));
            free(reject);
        }
    }

    free(sbuf);
    free(dest);
#else
    (void)data;
    (void)size;
#endif
    return 0;
}
