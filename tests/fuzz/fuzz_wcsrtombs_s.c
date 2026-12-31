/* libFuzzer harness for wcsrtombs_s, see fuzz.h. Compared to wcsrtombs()
   in the C.UTF-8 locale, also the updated *srcp and *ps.
   SPDX-License-Identifier: MIT */
#include "fuzz_wchar.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
#ifndef SAFECLIB_DISABLE_WCHAR
    fuzz_in in = {data, size};
    size_t dsz = fuzz_size(&in, FUZZ_MAX_SIZE);
    size_t ssz = 1 + fuzz_size(&in, FUZZ_MAX_SIZE / 2);
    rsize_t dmax = fuzz_dmax(&in, dsz, RSIZE_MAX_WSTR);
    rsize_t len = fuzz_dmax(&in, dsz + fuzz_size(&in, dsz), RSIZE_MAX_WSTR);
    unsigned mode = fuzz_op(&in, 12);
    char *buf = fuzz_str(&in, dsz, 0);
    wchar_t *sbuf = fuzz_wcs(&in, ssz, 1);
    char *orig = (char *)fuzz_dup(buf, dsz);
    char *dest = buf;
    const wchar_t *src = sbuf, *s2;
    const wchar_t **srcp = &src;
    char mb[FUZZ_MAX_SIZE * 8];
    size_t retval = 42, *retvalp = &retval, n;
    mbstate_t ps, ps2;
    mbstate_t *psp = &ps;
    int srcnull;
    errno_t rc;

    fuzz_wchar_init();
    memset(&ps, 0, sizeof(ps));
    memset(&ps2, 0, sizeof(ps2));
    switch (mode) {
    case 0:
        retvalp = NULL;
        break;
    case 1:
        psp = NULL;
        break;
    case 2:
        dest = NULL;
        if (fuzz_bool(&in))
            dmax = fuzz_size(&in, FUZZ_MAX_SIZE);
        break;
    case 3:
        srcp = NULL;
        break;
    case 4:
        src = NULL;
        break;
    case 5: /* dest is the object *srcp */
        dest = (char *)&src;
        if (dmax <= RSIZE_MAX_WSTR && dmax > sizeof(src))
            dmax = sizeof(src);
        break;
    default:
        break;
    }

    srcnull = !srcp || !src;
    errno = ERANGE; /* a stale errno */
    rc = wcsrtombs_s(retvalp, dest, dmax, srcp, len, psp);

    if (!retvalp || !psp) {
        FUZZ_ASSERT(rc == ESNULLP);
        FUZZ_ASSERT(!memcmp(orig, buf, dsz));
        FUZZ_ASSERT(src == sbuf);
        goto done;
    }
    if (dest && dmax == 0) {
        FUZZ_ASSERT(rc == ESZEROL);
        FUZZ_ASSERT(!memcmp(orig, buf, dsz));
        goto done;
    }
    if (dest && (dmax > RSIZE_MAX_WSTR || len > RSIZE_MAX_WSTR)) {
        FUZZ_ASSERT(rc == ESLEMAX);
        FUZZ_ASSERT(!memcmp(orig, buf, dsz));
        goto done;
    }
    if (srcnull) {
        FUZZ_ASSERT(rc == ESNULLP);
        if (dest)
            FUZZ_CLEARED(dest, dmax);
        FUZZ_ASSERT_UNCHANGED(orig, buf, dest ? dmax : 0, dsz);
        goto done;
    }
    if (dest == (const char *)srcp) {
        FUZZ_ASSERT(rc == ESOVRLP);
        FUZZ_ASSERT(src == sbuf);
        goto done;
    }

    s2 = sbuf;
    if (!dest) {
        n = wcsrtombs(NULL, &s2, len, &ps2);
        FUZZ_ASSERT(retval == n);
        if (n < dmax)
            FUZZ_ASSERT(rc == EOK);
        else
            FUZZ_ASSERT(rc == (n == (size_t)-1 ? EILSEQ : ESNOSPC));
        FUZZ_ASSERT(src == s2);
        FUZZ_ASSERT(!memcmp(orig, buf, dsz));
        goto done;
    }
    /* with len >= dmax only a complete conversion fits, else it is
       truncated to len bytes */
    if (len >= dmax) {
        n = wcsrtombs(NULL, &s2, len, &ps2);
        if (n < dmax) {
            s2 = sbuf;
            memset(&ps2, 0, sizeof(ps2));
            FUZZ_ASSERT(wcsrtombs(mb, &s2, dmax, &ps2) == n);
        }
    } else {
        n = wcsrtombs(mb, &s2, len, &ps2);
    }
    if (n == (size_t)-1) {
        FUZZ_ASSERT(rc == EILSEQ);
        FUZZ_ASSERT(retval == (size_t)-1);
        FUZZ_CLEARED(dest, dmax);
    } else if (n < dmax) {
        FUZZ_ASSERT(rc == EOK);
        FUZZ_ASSERT(retval == n);
        FUZZ_ASSERT(!memcmp(dest, mb, n));
        FUZZ_ASSERT(src == s2);
        FUZZ_ASSERT(!memcmp(&ps, &ps2, sizeof(ps)));
#ifdef SAFECLIB_STR_NULL_SLACK
        FUZZ_ASSERT(fuzz_zero(dest, n, dmax));
#endif
    } else {
        FUZZ_ASSERT(rc == ESNOSPC);
        FUZZ_ASSERT(retval == n);
        FUZZ_ASSERT(src == sbuf);
        FUZZ_CLEARED(dest, dmax);
    }
    FUZZ_ASSERT_UNCHANGED(orig, buf, dmax, dsz);

done:
    free(orig);
    free(sbuf);
    free(buf);
#else
    (void)data;
    (void)size;
#endif
    return 0;
}
