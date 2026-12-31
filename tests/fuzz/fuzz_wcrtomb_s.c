/* libFuzzer harness for wcrtomb_s, see fuzz.h. Compared to wcrtomb() in
   the C.UTF-8 locale.
   SPDX-License-Identifier: MIT */
#include "fuzz_wchar.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
#ifndef SAFECLIB_DISABLE_WCHAR
    fuzz_in in = {data, size};
    size_t dsz = fuzz_size(&in, 8);
    rsize_t dmax = fuzz_dmax(&in, dsz, RSIZE_MAX_WSTR);
    unsigned mode = fuzz_op(&in, 10);
    wchar_t wc = fuzz_wchar(&in);
    char *buf = fuzz_str(&in, dsz, 0);
    char *orig = (char *)fuzz_dup(buf, dsz);
    char *dest = buf;
    char mb[MB_LEN_MAX];
    size_t retval = 42, *retvalp = &retval, n;
    mbstate_t ps, ps0;
    mbstate_t *psp = &ps;
    errno_t rc;

    fuzz_wchar_init();
    memset(&ps, 0, sizeof(ps));
    memset(&ps0, 0, sizeof(ps0));
    switch (mode) {
    case 0:
        retvalp = NULL;
        break;
    case 1:
        psp = NULL;
        break;
    case 2: /* only resets the state, as with L'\0' */
        dest = NULL;
        if (fuzz_bool(&in))
            dmax = 0;
        break;
    default:
        break;
    }

    errno = ERANGE; /* a stale errno */
    rc = wcrtomb_s(retvalp, dest, dmax, wc, psp);

    if (!retvalp || !psp) {
        FUZZ_ASSERT(rc == ESNULLP);
        FUZZ_ASSERT(!memcmp(orig, buf, dsz));
    } else if (!dest) {
        if (dmax) {
            FUZZ_ASSERT(rc == ESNULLP);
        } else {
            FUZZ_ASSERT(rc == EOK);
            FUZZ_ASSERT(retval == 1);
            FUZZ_ASSERT(mbsinit(&ps));
        }
        FUZZ_ASSERT(!memcmp(orig, buf, dsz));
    } else if (dmax == 0) {
        FUZZ_ASSERT(rc == ESZEROL);
        FUZZ_ASSERT(!memcmp(orig, buf, dsz));
    } else if (dmax > RSIZE_MAX_WSTR) {
        FUZZ_ASSERT(rc == ESLEMAX);
        FUZZ_ASSERT(!memcmp(orig, buf, dsz));
    } else {
        n = wcrtomb(mb, wc, &ps0);
        if (n == (size_t)-1) {
            FUZZ_ASSERT(rc == EILSEQ);
            FUZZ_ASSERT(retval == (size_t)-1);
            FUZZ_CLEARED(dest, dmax);
        } else if (n < dmax) {
            FUZZ_ASSERT(rc == EOK);
            FUZZ_ASSERT(retval == n);
            FUZZ_ASSERT(!memcmp(dest, mb, n));
            FUZZ_ASSERT(mbsinit(&ps));
#ifdef SAFECLIB_STR_NULL_SLACK
            FUZZ_ASSERT(fuzz_zero(dest, n, dmax));
#else
            FUZZ_ASSERT(dest[n] == '\0');
#endif
        } else {
            FUZZ_ASSERT(rc == ESNOSPC);
            FUZZ_ASSERT(dest[0] == '\0');
#ifdef SAFECLIB_STR_NULL_SLACK
            FUZZ_CLEARED(dest, dmax);
#endif
        }
        FUZZ_ASSERT_UNCHANGED(orig, buf, dmax, dsz);
    }

    free(orig);
    free(buf);
#else
    (void)data;
    (void)size;
#endif
    return 0;
}
