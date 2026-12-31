/* libFuzzer harness for mbsrtowcs_s, see fuzz.h. Compared to mbsrtowcs()
   in the C.UTF-8 locale, also the updated *srcp and *ps, starting in the
   initial or a partial conversion state.
   SPDX-License-Identifier: MIT */
#include "fuzz_wchar.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
#ifndef SAFECLIB_DISABLE_WCHAR
    fuzz_in in = {data, size};
    size_t dsz = fuzz_size(&in, FUZZ_MAX_SIZE / 2);
    size_t ssz = 1 + fuzz_size(&in, FUZZ_MAX_SIZE);
    rsize_t dmax = fuzz_dmax(&in, dsz, RSIZE_MAX_WSTR);
    rsize_t len = fuzz_dmax(&in, dsz + fuzz_size(&in, dsz), RSIZE_MAX_WSTR);
    unsigned mode = fuzz_op(&in, 12);
    wchar_t *buf = fuzz_wcs(&in, dsz, 0);
    char *sbuf = fuzz_str(&in, ssz, 1);
    wchar_t *orig = (wchar_t *)fuzz_dup(buf, dsz * sizeof(wchar_t));
    wchar_t *dest = buf;
    const char *src = sbuf, *s2;
    const char **srcp = &src;
    wchar_t w[FUZZ_MAX_SIZE + 1];
    size_t retval = 42, *retvalp = &retval, n;
    mbstate_t ps, ps2;
    mbstate_t *psp = &ps;
    int srcnull;
    errno_t rc;

    fuzz_wchar_init();
    memset(&ps, 0, sizeof(ps));
    if (fuzz_op(&in, 4) == 0) {
        /* start within a multibyte character */
        char pre[3];
        size_t k = 1 + fuzz_index(&in, 3), i;
        for (i = 0; i < k; i++)
            pre[i] = fuzz_char(&in);
        if (mbrtowc(NULL, pre, k, &ps) != (size_t)-2)
            memset(&ps, 0, sizeof(ps));
    }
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
        dest = (wchar_t *)(void *)&src;
        if (dmax <= RSIZE_MAX_WSTR && dmax > sizeof(src) / sizeof(wchar_t))
            dmax = sizeof(src) / sizeof(wchar_t);
        break;
    case 6: /* dest is the string *srcp */
        dest = (wchar_t *)(void *)sbuf;
        if (dmax <= RSIZE_MAX_WSTR && dmax > ssz / sizeof(wchar_t))
            dmax = ssz / sizeof(wchar_t);
        break;
    default:
        break;
    }
    memcpy(&ps2, &ps, sizeof(ps));

    srcnull = !srcp || !src;
    errno = ERANGE; /* a stale errno */
    rc = mbsrtowcs_s(retvalp, dest, dmax, srcp, len, psp);

    if (!retvalp || !psp) {
        FUZZ_ASSERT(rc == ESNULLP);
        FUZZ_WUNCHANGED(orig, buf, 0, dsz);
        FUZZ_ASSERT(src == sbuf);
        goto done;
    }
    if (dest && dmax == 0) {
        FUZZ_ASSERT(rc == ESZEROL);
        FUZZ_WUNCHANGED(orig, buf, 0, dsz);
        goto done;
    }
    if (dest && (dmax > RSIZE_MAX_WSTR || len > RSIZE_MAX_WSTR)) {
        FUZZ_ASSERT(rc == ESLEMAX);
        FUZZ_WUNCHANGED(orig, buf, 0, dsz);
        goto done;
    }
    if (srcnull) {
        FUZZ_ASSERT(rc == ESNULLP);
        FUZZ_WCLEARED(dest, dmax);
        FUZZ_WUNCHANGED(orig, buf, dmax, dsz);
        goto done;
    }
    if ((void *)dest == (void *)srcp || (const char *)dest == src) {
        FUZZ_ASSERT(rc == ESOVRLP);
        FUZZ_ASSERT(src == sbuf);
        goto done;
    }

    s2 = sbuf;
    if (!dest) {
        n = mbsrtowcs(NULL, &s2, len, &ps2);
        FUZZ_ASSERT(retval == n);
        FUZZ_ASSERT(rc == (n == (size_t)-1 ? EILSEQ : EOK));
        if (n != (size_t)-1) {
            FUZZ_ASSERT(src == s2);
            FUZZ_ASSERT(!memcmp(&ps, &ps2, sizeof(ps)));
        }
        FUZZ_WUNCHANGED(orig, buf, 0, dsz);
        goto done;
    }
    /* with len >= dmax only a complete conversion fits, else it is
       truncated to len wide chars */
    if (len >= dmax) {
        mbstate_t ps1;
        memcpy(&ps1, &ps2, sizeof(ps1));
        n = mbsrtowcs(NULL, &s2, len, &ps2);
        if (n < dmax) {
            s2 = sbuf;
            memcpy(&ps2, &ps1, sizeof(ps2));
            FUZZ_ASSERT(mbsrtowcs(w, &s2, dmax, &ps2) == n);
        }
    } else {
        n = mbsrtowcs(w, &s2, len, &ps2);
    }
    if (n == (size_t)-1) {
        FUZZ_ASSERT(rc == EILSEQ);
        FUZZ_ASSERT(retval == (size_t)-1);
        FUZZ_WCLEARED(dest, dmax);
    } else if (n < dmax) {
        FUZZ_ASSERT(rc == EOK);
        FUZZ_ASSERT(retval == n);
        FUZZ_ASSERT(!wmemcmp(dest, w, n));
        FUZZ_ASSERT(src == s2);
        FUZZ_ASSERT(!memcmp(&ps, &ps2, sizeof(ps)));
#ifdef SAFECLIB_STR_NULL_SLACK
        FUZZ_ASSERT(fuzz_wzero(dest, n, dmax));
#else
        FUZZ_ASSERT(dest[n] == L'\0');
#endif
    } else {
        FUZZ_ASSERT(rc == ESNOSPC);
        FUZZ_ASSERT(retval == n);
        FUZZ_ASSERT(src == sbuf);
        FUZZ_WCLEARED(dest, dmax);
    }
    FUZZ_WUNCHANGED(orig, buf, dmax, dsz);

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
