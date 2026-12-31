/* libFuzzer harness for wcstombs_s, see fuzz.h. Compared to wcstombs() in
   the C.UTF-8 locale.
   SPDX-License-Identifier: MIT */
#include "fuzz_wchar.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
#ifndef SAFECLIB_DISABLE_WCHAR
    fuzz_in in = {data, size};
    size_t dsz = fuzz_size(&in, FUZZ_MAX_SIZE);
    size_t ssz = 1 + fuzz_size(&in, FUZZ_MAX_SIZE / 2);
    rsize_t dmax = fuzz_dmax(&in, dsz, RSIZE_MAX_WSTR);
    rsize_t len = fuzz_dmax(&in, dsz + fuzz_size(&in, dsz), RSIZE_MAX_WSTR);
    unsigned mode = fuzz_op(&in, 10);
    char *buf = fuzz_str(&in, dsz, 0);
    wchar_t *sbuf = fuzz_wcs(&in, ssz, 1);
    char *orig = (char *)fuzz_dup(buf, dsz);
    char *dest = buf;
    const wchar_t *src = sbuf;
    char mb[FUZZ_MAX_SIZE * 8];
    size_t retval = 42, *retvalp = &retval, need, n;
    errno_t rc;

    fuzz_wchar_init();
    switch (mode) {
    case 0:
        retvalp = NULL;
        break;
    case 1:
        dest = NULL;
        if (fuzz_bool(&in))
            dmax = fuzz_size(&in, FUZZ_MAX_SIZE);
        break;
    case 2:
        src = NULL;
        break;
    case 3: /* the same object */
        dest = (char *)sbuf;
        if (dmax <= RSIZE_MAX_WSTR && dmax > ssz * sizeof(wchar_t))
            dmax = ssz * sizeof(wchar_t);
        break;
    default:
        break;
    }

    errno = ERANGE; /* a stale errno */
    rc = wcstombs_s(retvalp, dest, dmax, src, len);

    if (!retvalp) {
        FUZZ_ASSERT(rc == ESNULLP);
        FUZZ_ASSERT(!memcmp(orig, buf, dsz));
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
    if (!src) {
        FUZZ_ASSERT(rc == ESNULLP);
        FUZZ_CLEARED(dest, dmax);
        FUZZ_ASSERT_UNCHANGED(orig, buf, dmax, dsz);
        goto done;
    }
    if (dest == (const char *)src) {
        FUZZ_ASSERT(rc == ESOVRLP);
        goto done;
    }

    need = wcstombs(NULL, src, 0);
    if (!dest) {
        FUZZ_ASSERT(retval == need);
        if (need < dmax)
            FUZZ_ASSERT(rc == EOK);
        else
            FUZZ_ASSERT(rc == (need == (size_t)-1 ? EILSEQ : ESNOSPC));
        FUZZ_ASSERT(!memcmp(orig, buf, dsz));
        goto done;
    }
    /* with len >= dmax only a complete conversion fits, else it is
       truncated to len bytes */
    n = len >= dmax ? need : wcstombs(mb, src, len);
    if (n == (size_t)-1) {
        FUZZ_ASSERT(rc == EILSEQ);
        FUZZ_ASSERT(retval == (size_t)-1);
        FUZZ_CLEARED(dest, dmax);
    } else if (n < dmax) {
        if (len >= dmax)
            wcstombs(mb, src, dmax);
        FUZZ_ASSERT(rc == EOK);
        FUZZ_ASSERT(retval == n);
        FUZZ_ASSERT(!memcmp(dest, mb, n));
#ifdef SAFECLIB_STR_NULL_SLACK
        FUZZ_ASSERT(fuzz_zero(dest, n, dmax));
#else
        FUZZ_ASSERT(dest[n] == '\0');
#endif
    } else {
        FUZZ_ASSERT(rc == ESNOSPC);
        FUZZ_ASSERT(retval == n);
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
