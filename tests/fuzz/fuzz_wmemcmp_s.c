/* libFuzzer harness for wmemcmp_s, see fuzz.h.
   SPDX-License-Identifier: MIT */
#include "fuzz_extwchar.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
#if !defined(SAFECLIB_DISABLE_WCHAR) && !defined(SAFECLIB_DISABLE_EXTENSIONS)
    fuzz_in in = {data, size};
    size_t dsz = fuzz_size(&in, FUZZ_MAX_SIZE);
    size_t ssz = fuzz_size(&in, FUZZ_MAX_SIZE);
    rsize_t dlen = fuzz_dmax(&in, dsz, RSIZE_MAX_WMEM);
    rsize_t slen = fuzz_dmax(&in, ssz, RSIZE_MAX_WMEM);
    unsigned mode = fuzz_op(&in, 8);
    wchar_t *dest = fuzz_wcs(&in, dsz, 0);
    wchar_t *sbuf = fuzz_wcs(&in, ssz, 0);
    wchar_t *dorig = fuzz_dup(dest, FUZZ_WSZ(dsz));
    wchar_t *sorig = fuzz_dup(sbuf, FUZZ_WSZ(ssz));
    const wchar_t *d = dest;
    const wchar_t *s = sbuf;
    int diff = 12345;
    int *diffp = &diff;
    errno_t rc;
    size_t i;

    fuzz_init();
    switch (mode) {
    case 0:
        d = NULL;
        break;
    case 1:
        s = NULL;
        break;
    case 2:
        diffp = NULL;
        break;
    case 3: /* the same buffer */
        s = dest;
        if (slen <= RSIZE_MAX_WMEM && slen > dsz)
            slen = dsz;
        break;
    case 4: /* a copy with one difference */
        if (ssz >= dsz) {
            memcpy(sbuf, dest, FUZZ_WSZ(dsz));
            if (dsz)
                sbuf[fuzz_index(&in, dsz)] = fuzz_wchar(&in);
            memcpy(sorig, sbuf, FUZZ_WSZ(ssz));
        }
        break;
    default:
        break;
    }

    rc = wmemcmp_s(d, dlen, s, slen, diffp);

    if (!diffp) {
        FUZZ_ASSERT(rc == ESNULLP);
        FUZZ_ASSERT(diff == 12345);
    } else if (!d || !s) {
        FUZZ_ASSERT(rc == ESNULLP);
    } else if (dlen == 0) {
        FUZZ_ASSERT(rc == ESZEROL);
    } else if (dlen > RSIZE_MAX_WMEM) {
        FUZZ_ASSERT(rc == ESLEMAX);
    } else if (slen == 0) {
        FUZZ_ASSERT(rc == ESZEROL);
    } else if (slen > RSIZE_MAX_WMEM) {
        FUZZ_ASSERT(rc == ESLEMAX);
    } else if (slen > dlen) {
        FUZZ_ASSERT(rc == ESNOSPC);
    } else {
        int model = 0;
        FUZZ_ASSERT(rc == EOK);
        for (i = 0; i < slen; i++) {
            if (d[i] != s[i]) {
                model = d[i] < s[i] ? -1 : 1;
                break;
            }
        }
        FUZZ_ASSERT(diff == model);
        FUZZ_ASSERT(fuzz_sgn(wmemcmp(d, s, slen)) == model);
    }
    /* the default diff on errors */
    if (diffp && rc != EOK)
        FUZZ_ASSERT(diff == -1);
    FUZZ_ASSERT(!memcmp(dest, dorig, FUZZ_WSZ(dsz)));
    FUZZ_ASSERT(!memcmp(sbuf, sorig, FUZZ_WSZ(ssz)));

    free(sorig);
    free(dorig);
    free(sbuf);
    free(dest);
#else
    (void)data;
    (void)size;
#endif
    return 0;
}
