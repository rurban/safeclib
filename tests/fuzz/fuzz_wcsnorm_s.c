/* libFuzzer harness for wcsnorm_s, see fuzz.h.
   SPDX-License-Identifier: MIT */
#include "fuzz_extwchar.h"

#if !defined(SAFECLIB_DISABLE_WCHAR) && !defined(SAFECLIB_DISABLE_EXTENSIONS)
/* normalizes the terminated src into a new big enough buffer, NULL on
   errors */
static wchar_t *fuzz_norm(const wchar_t *src, wcsnorm_mode_t mode,
                          rsize_t *lenp) {
    /* a canonical decomposition expands to max 4 */
    const size_t n = 4 * wcslen(src) + 8;
    wchar_t *p = (wchar_t *)malloc(FUZZ_WSZ(n));
    if (!p)
        abort();
    if (wcsnorm_s(p, n, src, mode, lenp) != EOK) {
        free(p);
        return NULL;
    }
    FUZZ_ASSERT(*lenp == wcslen(p));
    return p;
}

/* norm(norm(s)) == norm(s) */
static void fuzz_idempotent(const wchar_t *s, size_t len, wcsnorm_mode_t mode) {
    rsize_t len2;
    wchar_t *p = fuzz_norm(s, mode, &len2);
    FUZZ_ASSERT(p);
    FUZZ_ASSERT(len2 == len);
    FUZZ_ASSERT(!memcmp(p, s, FUZZ_WSZ(len)));
    free(p);
}
#endif

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
#if !defined(SAFECLIB_DISABLE_WCHAR) && !defined(SAFECLIB_DISABLE_EXTENSIONS)
    fuzz_in in = {data, size};
    size_t dsz = fuzz_size(&in, FUZZ_MAX_SIZE);
    /* src is terminated */
    size_t ssz = 1 + fuzz_size(&in, 16);
    rsize_t dmax = fuzz_dmax(&in, dsz, RSIZE_MAX_WSTR);
    unsigned mode = fuzz_op(&in, 16);
    const wcsnorm_mode_t nmode = (wcsnorm_mode_t)fuzz_op(&in, 6);
    wchar_t *buf = fuzz_wcs(&in, dsz, 0);
    wchar_t *sbuf = fuzz_wcs(&in, ssz, 1);
    wchar_t *orig = fuzz_dup(buf, FUZZ_WSZ(dsz));
    wchar_t *sorig = fuzz_dup(sbuf, FUZZ_WSZ(ssz));
    wchar_t *dest = buf;
    const wchar_t *src = sbuf;
    rsize_t len = 12345;
    rsize_t *lenp = mode == 3 ? NULL : &len;
    errno_t rc;
    size_t i, off;

    fuzz_init();
    switch (mode) {
    case 0:
        dest = NULL;
        break;
    case 1:
        src = NULL;
        break;
    case 2:
        src = dest;
        break;
    case 4: /* src inside dest */
        if (!dsz)
            break;
        buf[dsz - 1] = L'\0';
        orig[dsz - 1] = L'\0';
        off = fuzz_index(&in, dsz);
        src = buf + off;
        break;
    case 5: /* dest inside src, dest[dmax] stays within sbuf */
        off = fuzz_index(&in, ssz);
        dest = sbuf + off;
        if (dmax <= RSIZE_MAX_WSTR && dmax > ssz - off)
            dmax = ssz - off;
        break;
    default:
        break;
    }

    rc = wcsnorm_s(dest, dmax, src, nmode, lenp);

    if (mode == 4 || mode == 5) {
        /* overlapping: only the memory safety and the rc set are checked */
        FUZZ_ASSERT(rc == EOK || rc == ESOVRLP || rc == ESNOSPC ||
                    rc == ESZEROL || rc == ESLEMIN || rc == ESLEMAX ||
                    rc == EOF);
    } else if (!dest) {
        FUZZ_ASSERT(rc == ESNULLP);
        FUZZ_ASSERT(!memcmp(buf, orig, FUZZ_WSZ(dsz)));
    } else if (!src) {
        FUZZ_ASSERT(rc == ESNULLP);
        if (dmax && dmax <= RSIZE_MAX_WSTR)
            FUZZ_ASSERT(dest[0] == L'\0');
        FUZZ_ASSERT_UNCHANGED(orig, buf,
                              dmax && dmax <= RSIZE_MAX_WSTR ? FUZZ_WSZ(1) : 0,
                              FUZZ_WSZ(dsz));
    } else if (dmax == 0) {
        FUZZ_ASSERT(rc == ESZEROL);
        FUZZ_ASSERT(!memcmp(buf, orig, FUZZ_WSZ(dsz)));
    } else if (dmax < 5) {
        FUZZ_ASSERT(rc == ESLEMIN);
        FUZZ_ASSERT(dest[0] == L'\0');
        FUZZ_ASSERT_UNCHANGED(orig, buf, FUZZ_WSZ(1), FUZZ_WSZ(dsz));
    } else if (dmax > RSIZE_MAX_WSTR) {
        FUZZ_ASSERT(rc == ESLEMAX);
        FUZZ_ASSERT(!memcmp(buf, orig, FUZZ_WSZ(dsz)));
    } else if (src == dest) {
        FUZZ_ASSERT(rc == ESOVRLP);
        FUZZ_ASSERT(!memcmp(buf, orig, FUZZ_WSZ(dsz)));
    } else {
#ifndef HAVE_NORM_COMPAT
        if (nmode == WCSNORM_NFKD || nmode == WCSNORM_NFKC) {
            FUZZ_ASSERT(rc == EOF);
            FUZZ_ASSERT(dest[0] == L'\0');
            FUZZ_ASSERT_UNCHANGED(orig, buf, FUZZ_WSZ(1), FUZZ_WSZ(dsz));
            goto done;
        }
#endif
        if (fuzz_wbeyond(src, ssz))
            /* or too small before */
            FUZZ_ASSERT(rc == ESLEMAX || rc == ESNOSPC);
        else
            FUZZ_ASSERT(rc == EOK || rc == ESNOSPC);
        if (rc == EOK) {
            const size_t l = wcslen(dest);
            FUZZ_ASSERT(l < dmax);
            FUZZ_ASSERT(lenp == NULL || len == l);
            for (i = l; i < dmax; i++)
                FUZZ_ASSERT(dest[i] == L'\0');
            if (nmode == WCSNORM_NFD || nmode == WCSNORM_NFC) {
                rsize_t l1, l2;
                wchar_t *p1, *p2;
                fuzz_idempotent(dest, l, nmode);
                /* NFC(NFD(s)) == NFC(s), NFD(NFC(s)) == NFD(s) */
                p1 = fuzz_norm(dest, nmode ^ 1, &l1);
                p2 = fuzz_norm(src, nmode ^ 1, &l2);
                FUZZ_ASSERT(p1 && p2);
                FUZZ_ASSERT(l1 == l2);
                FUZZ_ASSERT(!memcmp(p1, p2, FUZZ_WSZ(l1)));
                free(p2);
                free(p1);
            }
        } else {
            for (i = 0; i < dmax; i++)
                FUZZ_ASSERT(dest[i] == L'\0');
        }
        FUZZ_ASSERT_UNCHANGED(orig, buf, FUZZ_WSZ(dmax), FUZZ_WSZ(dsz));
    }
#ifndef HAVE_NORM_COMPAT
done:
#endif
    if (mode != 5)
        FUZZ_ASSERT(!memcmp(sbuf, sorig, FUZZ_WSZ(ssz)));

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
