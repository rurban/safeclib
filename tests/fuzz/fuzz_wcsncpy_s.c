/* libFuzzer harness for wcsncpy_s, see fuzz.h.
   SPDX-License-Identifier: MIT */
#include "fuzz_wchar.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
#ifndef SAFECLIB_DISABLE_WCHAR
    fuzz_in in = {data, size};
    size_t dsz = fuzz_size(&in, FUZZ_MAX_SIZE);
    size_t ssz = fuzz_size(&in, FUZZ_MAX_SIZE);
    rsize_t dmax = fuzz_dmax(&in, dsz, RSIZE_MAX_WSTR);
    /* mostly within src, else up to 2 * ssz, or above the max */
    rsize_t slen = fuzz_dmax(&in, ssz + fuzz_size(&in, ssz), RSIZE_MAX_WSTR);
    unsigned mode = fuzz_op(&in, 10);
    wchar_t *buf = fuzz_wcs(&in, dsz, fuzz_bool(&in));
    wchar_t *sbuf = fuzz_wcs(&in, ssz, fuzz_bool(&in));
    wchar_t *orig = (wchar_t *)fuzz_dup(buf, dsz * sizeof(wchar_t));
    wchar_t *dest = buf;
    const wchar_t *src = sbuf;
    size_t off;
    errno_t rc;

    fuzz_wchar_init();
    /* src is read up to min(slen, dmax) wide chars or its NUL */
    if (ssz && wcsnlen(sbuf, ssz) == ssz && ssz < slen && ssz < dmax)
        sbuf[ssz - 1] = L'\0';
    if (!ssz)
        src = L"";
    switch (mode) {
    case 0: /* src inside dest */
        if (!dsz)
            break;
        off = fuzz_index(&in, dsz);
        buf[dsz - 1] = L'\0';
        orig[dsz - 1] = L'\0';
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

    rc = wcsncpy_s(dest, dmax, src, slen);

    if (mode <= 1) {
        /* overlapping: only the memory safety and the rc set are checked */
        FUZZ_ASSERT(rc == EOK || rc == ESOVRLP || rc == ESNOSPC ||
                    rc == ESZEROL || rc == ESLEMAX);
    } else if (!dest) {
        FUZZ_ASSERT(rc == ESNULLP);
    } else if (dmax == 0) {
        FUZZ_ASSERT(rc == ESZEROL);
        FUZZ_WUNCHANGED(orig, dest, 0, dsz);
    } else if (dmax > RSIZE_MAX_WSTR) {
        FUZZ_ASSERT(rc == ESLEMAX);
        FUZZ_WUNCHANGED(orig, dest, 0, dsz);
    } else if (slen == 0) {
        /* as in the msvcrt src is not checked */
        FUZZ_ASSERT(rc == EOK);
#ifdef SAFECLIB_STR_NULL_SLACK
        FUZZ_WCLEARED(dest, dmax);
#else
        FUZZ_ASSERT(dest[0] == L'\0');
#endif
        FUZZ_WUNCHANGED(orig, dest, dmax, dsz);
    } else if (!src) {
        FUZZ_ASSERT(rc == ESNULLP);
        FUZZ_WCLEARED(dest, dmax);
        FUZZ_WUNCHANGED(orig, dest, dmax, dsz);
    } else if (slen > RSIZE_MAX_WSTR) {
        FUZZ_ASSERT(rc == ESLEMAX);
        FUZZ_WCLEARED(dest, dmax);
        FUZZ_WUNCHANGED(orig, dest, dmax, dsz);
    } else {
        /* the copy stops at the NUL of src, after slen wide chars, or with
           no space left in dmax */
        size_t len = wcsnlen(src, slen < dmax ? slen : dmax);
        if (len < dmax) {
            FUZZ_ASSERT(rc == EOK);
            FUZZ_ASSERT(!wmemcmp(dest, src, len));
            FUZZ_ASSERT(dest[len] == L'\0');
#ifdef SAFECLIB_STR_NULL_SLACK
            FUZZ_ASSERT(fuzz_wzero(dest, len, dmax));
#endif
        } else {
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
