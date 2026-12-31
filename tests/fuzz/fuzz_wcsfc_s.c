/* libFuzzer harness for wcsfc_s, see fuzz.h.
   SPDX-License-Identifier: MIT */
#include "fuzz_extwchar.h"
#include <ctype.h>

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
#if !defined(SAFECLIB_DISABLE_WCHAR) && !defined(SAFECLIB_DISABLE_EXTENSIONS)
    fuzz_in in = {data, size};
    size_t dsz = fuzz_size(&in, FUZZ_MAX_SIZE);
    /* src is terminated */
    size_t ssz = 1 + fuzz_size(&in, 16);
    rsize_t dmax = fuzz_dmax(&in, dsz, RSIZE_MAX_WSTR);
    unsigned mode = fuzz_op(&in, 16);
    wchar_t *dest = fuzz_wcs(&in, dsz, 0);
    wchar_t *src = fuzz_wcs(&in, ssz, 1);
    wchar_t *orig = fuzz_dup(dest, FUZZ_WSZ(dsz));
    wchar_t *sorig = fuzz_dup(src, FUZZ_WSZ(ssz));
    /* big enough for any folding */
    const size_t bsz = 5 * ssz + 5;
    wchar_t *big = (wchar_t *)malloc(FUZZ_WSZ(bsz));
    rsize_t len = 12345;
    rsize_t *lenp = mode == 2 ? NULL : &len;
    const size_t slen = wcslen(src);
    errno_t rc, rcb;
    rsize_t blen;
    size_t i;

    fuzz_init();
    if (!big)
        abort();

    rc = wcsfc_s(mode == 0 ? NULL : dest, dmax, mode == 1 ? NULL : src, lenp);
    rcb = wcsfc_s(big, bsz, src, &blen);

    if (lenp && rc != EOK && rc != ESNOSPC)
        FUZZ_ASSERT(len == 0);
    if (mode == 0) {
        FUZZ_ASSERT(rc == ESNULLP);
        FUZZ_ASSERT(!memcmp(dest, orig, FUZZ_WSZ(dsz)));
    } else if (dmax == 0) {
        FUZZ_ASSERT(rc == ESZEROL);
        FUZZ_ASSERT(!memcmp(dest, orig, FUZZ_WSZ(dsz)));
    } else if (dmax > RSIZE_MAX_WSTR) {
        FUZZ_ASSERT(rc == ESLEMAX);
        FUZZ_ASSERT(!memcmp(dest, orig, FUZZ_WSZ(dsz)));
    } else {
        if (mode == 1) {
            FUZZ_ASSERT(rc == ESNULLP);
        } else if (fuzz_wbeyond(src, ssz)) {
            /* or too small before */
            FUZZ_ASSERT(rc == ESLEMAX || rc == ESNOSPC);
            FUZZ_ASSERT(rcb == ESLEMAX);
        } else {
            FUZZ_ASSERT(rcb == EOK);
            FUZZ_ASSERT(rc == EOK || rc == ESNOSPC);
        }
        if (rc == EOK) {
            /* the same with any big enough dmax */
            FUZZ_ASSERT(lenp == NULL || len == blen);
            FUZZ_ASSERT(blen < dmax);
            FUZZ_ASSERT(!memcmp(dest, big, FUZZ_WSZ(blen + 1)));
            for (i = blen; i < dmax; i++)
                FUZZ_ASSERT(dest[i] == L'\0');
        } else {
            for (i = 0; i < dmax; i++)
                FUZZ_ASSERT(dest[i] == L'\0');
        }
        FUZZ_ASSERT_UNCHANGED(orig, dest, FUZZ_WSZ(dmax), FUZZ_WSZ(dsz));
    }
    FUZZ_ASSERT(!memcmp(src, sorig, FUZZ_WSZ(ssz)));

    if (rcb == EOK) {
        int ascii = 1;
        FUZZ_ASSERT(blen == wcslen(big));
        for (i = 0; i < slen; i++)
            if ((uint32_t)src[i] >= 128)
                ascii = 0;
        if (ascii) {
            FUZZ_ASSERT(blen == slen);
            for (i = 0; i < slen; i++)
                FUZZ_ASSERT(big[i] == tolower((int)src[i]));
        }
        /* case-folding is idempotent, but not the final sigma rule */
        if (!wcschr(src, 0x3a3)) {
            const size_t b2sz = 5 * blen + 5;
            wchar_t *big2 = (wchar_t *)malloc(FUZZ_WSZ(b2sz));
            rsize_t blen2;
            if (!big2)
                abort();
            FUZZ_ASSERT(wcsfc_s(big2, b2sz, big, &blen2) == EOK);
            FUZZ_ASSERT(blen2 == blen);
            FUZZ_ASSERT(!memcmp(big2, big, FUZZ_WSZ(blen)));
            free(big2);
        }
    }

    free(big);
    free(sorig);
    free(orig);
    free(src);
    free(dest);
#else
    (void)data;
    (void)size;
#endif
    return 0;
}
