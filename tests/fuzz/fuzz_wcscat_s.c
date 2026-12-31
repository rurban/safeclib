/* libFuzzer harness for wcscat_s, see fuzz.h.
   SPDX-License-Identifier: MIT */
#include "fuzz_wchar.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
#ifndef SAFECLIB_DISABLE_WCHAR
    fuzz_in in = {data, size};
    size_t dsz = fuzz_size(&in, FUZZ_MAX_SIZE);
    size_t ssz = fuzz_size(&in, FUZZ_MAX_SIZE);
    rsize_t dmax = fuzz_dmax(&in, dsz, RSIZE_MAX_WSTR);
    unsigned mode = fuzz_op(&in, 10);
    wchar_t *buf = fuzz_wcs(&in, dsz, fuzz_bool(&in));
    wchar_t *sbuf = fuzz_wcs(&in, ssz, fuzz_bool(&in));
    wchar_t *orig;
    wchar_t *dest = buf;
    const wchar_t *src = sbuf;
    size_t off, dlen;
    errno_t rc;

    fuzz_wchar_init();
    /* mostly a short dest string */
    if (dsz && fuzz_bool(&in))
        buf[fuzz_index(&in, dsz)] = L'\0';
    /* src is a string: terminated, or at least dmax long */
    if (ssz && wcsnlen(sbuf, ssz) == ssz && ssz < dmax)
        sbuf[ssz - 1] = L'\0';
    if (!ssz)
        src = L"";
    switch (mode) {
    case 0: /* src inside dest */
        if (!dsz)
            break;
        off = fuzz_index(&in, dsz);
        buf[dsz - 1] = L'\0';
        src = buf + off;
        break;
    case 1: /* dest inside src, dest[dmax] stays within sbuf */
        if (!ssz)
            break;
        sbuf[ssz - 1] = L'\0';
        off = fuzz_index(&in, ssz);
        dest = sbuf + off;
        if (dmax <= RSIZE_MAX_WSTR && dmax > ssz - off)
            dmax = ssz - off;
        break;
    case 2:
        dest = NULL;
        break;
    case 3:
        src = NULL;
        break;
    default:
        break;
    }
    orig = (wchar_t *)fuzz_dup(buf, dsz * sizeof(wchar_t));

    rc = wcscat_s(dest, dmax, src);

    if (mode <= 1) {
        /* overlapping: only the memory safety and the rc set are checked */
        FUZZ_ASSERT(rc == EOK || rc == ESOVRLP || rc == ESNOSPC ||
                    rc == ESZEROL || rc == ESLEMAX || rc == ESUNTERM);
    } else if (!dest) {
        FUZZ_ASSERT(rc == ESNULLP);
    } else if (dmax == 0) {
        FUZZ_ASSERT(rc == ESZEROL);
        FUZZ_WUNCHANGED(orig, dest, 0, dsz);
    } else if (dmax > RSIZE_MAX_WSTR) {
        FUZZ_ASSERT(rc == ESLEMAX);
        FUZZ_WUNCHANGED(orig, dest, 0, dsz);
    } else if (!src) {
        FUZZ_ASSERT(rc == ESNULLP);
        FUZZ_WCLEARED(dest, dmax);
        FUZZ_WUNCHANGED(orig, dest, dmax, dsz);
    } else if ((dlen = wcsnlen(orig, dmax)) == dmax) {
        FUZZ_ASSERT(rc == ESUNTERM);
        FUZZ_WCLEARED(dest, dmax);
        FUZZ_WUNCHANGED(orig, dest, dmax, dsz);
    } else {
        size_t smax = ssz ? ssz : 1;
        size_t len = wcsnlen(src, smax);
        if (len < smax && dlen + len < dmax) {
            FUZZ_ASSERT(rc == EOK);
            FUZZ_WUNCHANGED(orig, dest, 0, dlen);
            FUZZ_ASSERT(!wmemcmp(dest + dlen, src, len + 1));
#ifdef SAFECLIB_STR_NULL_SLACK
            FUZZ_ASSERT(fuzz_wzero(dest, dlen + len, dmax));
#endif
        } else {
            /* src does not fit */
            FUZZ_ASSERT(rc == ESNOSPC);
            FUZZ_ASSERT(dest[0] == L'\0');
#ifdef SAFECLIB_STR_NULL_SLACK
            FUZZ_WCLEARED(dest, dmax);
#endif
        }
        FUZZ_WUNCHANGED(orig, dest, dmax, dsz);
    }

    free(orig);
    free(sbuf);
    free(buf);
#else
    (void)data;
    (void)size;
#endif
    return 0;
}
