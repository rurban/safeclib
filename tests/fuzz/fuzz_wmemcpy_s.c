/* libFuzzer harness for wmemcpy_s, see fuzz.h.
   SPDX-License-Identifier: MIT */
#include "fuzz_wchar.h"

#ifndef SAFECLIB_DISABLE_WCHAR
/* a dest of RSIZE_MAX_WMEM wide chars, allocated once and only touched
   where written */
static wchar_t *fuzz_wmem_max(void) {
    static wchar_t *big;
    if (!big) {
        big = (wchar_t *)malloc(RSIZE_MAX_WMEM * sizeof(wchar_t));
        if (!big)
            abort();
    }
    return big;
}
#endif

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
#ifndef SAFECLIB_DISABLE_WCHAR
    fuzz_in in = {data, size};
    size_t dsz = fuzz_size(&in, FUZZ_MAX_SIZE);
    size_t ssz = fuzz_size(&in, FUZZ_MAX_SIZE);
    rsize_t dlen = fuzz_dmax(&in, dsz, RSIZE_MAX_WMEM);
    /* mostly within src, else possibly too large for dest or the max */
    rsize_t count = fuzz_dmax(&in, ssz + fuzz_size(&in, dsz), RSIZE_MAX_WMEM);
    unsigned mode = fuzz_op(&in, 16);
    wchar_t *buf = fuzz_wcs(&in, dsz, 0);
    wchar_t *sbuf = fuzz_wcs(&in, ssz, 0);
    wchar_t *orig = (wchar_t *)fuzz_dup(buf, dsz * sizeof(wchar_t));
    wchar_t *dest = buf;
    const wchar_t *src = sbuf;
    size_t doff = 0, soff = 0, n = dsz;
    errno_t rc;

    fuzz_wchar_init();
    /* src has count readable wide chars, unless count > dlen is rejected */
    if (count > ssz && count <= dlen)
        count = ssz;
    switch (mode) {
    case 0: /* src and dest within buf, maybe overlapping */
    case 1:
        if (!dsz)
            break;
        doff = fuzz_index(&in, dsz);
        soff = fuzz_index(&in, dsz);
        dest = buf + doff;
        src = buf + soff;
        if (dlen <= RSIZE_MAX_WMEM && dlen > dsz - doff)
            dlen = dsz - doff;
        if (count <= dlen && count > dsz - soff)
            count = dsz - soff;
        break;
    case 2:
        dest = NULL;
        break;
    case 3:
        src = NULL;
        break;
    case 4: /* the maximal dest */
        dest = fuzz_wmem_max();
        dlen = RSIZE_MAX_WMEM;
        n = 0;
        if (count > ssz)
            count = ssz;
        break;
    case 5: /* dlen in bytes wraps around */
        dlen = SIZE_MAX / sizeof(wchar_t) + 1 + fuzz_size(&in, dsz);
        break;
    case 6: /* count in bytes wraps around */
        count = SIZE_MAX / sizeof(wchar_t) + 1 + fuzz_size(&in, ssz);
        break;
    default:
        break;
    }

    rc = wmemcpy_s(dest, dlen, src, count);

    if (count == 0) {
        FUZZ_ASSERT(rc == EOK);
        FUZZ_WUNCHANGED(orig, buf, 0, dsz);
    } else if (!dest) {
        FUZZ_ASSERT(rc == ESNULLP);
        FUZZ_WUNCHANGED(orig, buf, 0, dsz);
    } else if (dlen == 0) {
        FUZZ_ASSERT(rc == ESZEROL);
        FUZZ_WUNCHANGED(orig, buf, 0, dsz);
    } else if (dlen > RSIZE_MAX_WMEM) {
        FUZZ_ASSERT(rc == ESLEMAX);
        FUZZ_WUNCHANGED(orig, buf, 0, dsz);
    } else if (!src) {
        FUZZ_ASSERT(rc == ESNULLP);
        FUZZ_ASSERT(fuzz_wzero(dest, 0, dlen));
        FUZZ_WUNCHANGED(orig, buf, doff + dlen, n);
    } else if (count > dlen) {
        FUZZ_ASSERT(rc == (count > RSIZE_MAX_WMEM ? ESLEMAX : ESNOSPC));
        FUZZ_ASSERT(fuzz_wzero(dest, 0, dlen));
        FUZZ_WUNCHANGED(orig, buf, 0, doff);
        FUZZ_WUNCHANGED(orig, buf, doff + dlen, n);
    } else if (dest != src && ((dest < src && src < dest + dlen) ||
                               (src < dest && dest < src + count))) {
        FUZZ_ASSERT(rc == ESOVRLP);
        FUZZ_ASSERT(fuzz_wzero(dest, 0, dlen));
        FUZZ_WUNCHANGED(orig, buf, 0, doff);
        FUZZ_WUNCHANGED(orig, buf, doff + dlen, n);
    } else {
        FUZZ_ASSERT(rc == EOK);
        FUZZ_ASSERT(!wmemcmp(dest, mode <= 1 ? orig + soff : src, count));
        if (mode <= 1) {
            FUZZ_WUNCHANGED(orig, buf, 0, doff);
            FUZZ_WUNCHANGED(orig, buf, doff + count, n);
        } else if (mode != 4) {
            FUZZ_WUNCHANGED(orig, buf, count, n);
        }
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
