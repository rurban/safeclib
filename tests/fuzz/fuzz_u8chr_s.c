/* libFuzzer harness for u8chr_s, see fuzz.h.
   SPDX-License-Identifier: MIT */
#include "fuzz_u8a.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
#ifdef SAFECLIB_ENABLE_U8
    fuzz_in in = {data, size};
    size_t dsz = fuzz_size(&in, FUZZ_MAX_SIZE);
    rsize_t dmax = fuzz_dmax(&in, dsz, RSIZE_MAX_STR);
    unsigned mode = fuzz_op(&in, 8);
    /* dest is read up to the NUL or dmax bytes: unterminated is fine */
    char8_t *dest = fuzz_u8text(&in, dsz, fuzz_bool(&in), 1);
    char8_t *orig = (char8_t *)fuzz_dup(dest, dsz);
    char8_t *result = (char8_t *)"";
    int ch;
    errno_t rc;

    fuzz_init();
    switch (fuzz_op(&in, 4)) {
    case 0: /* any int */
        ch = (int)fuzz_u32(&in);
        break;
    case 1: /* a byte of dest, maybe past dmax */
        ch = dsz ? dest[fuzz_index(&in, dsz)] : 0;
        break;
    default:
        ch = fuzz_u8(&in);
        break;
    }

    {
        const char8_t *dp = mode == 0 ? NULL : dest;
        char8_t **rp = mode == 1 ? NULL : &result;
        rc = u8chr_s(dp, dmax, ch, rp);
    }

    FUZZ_ASSERT(!memcmp(dest, orig, dsz));
    if (mode == 1) {
        FUZZ_ASSERT(rc == ESNULLP);
    } else if (mode == 0) {
        FUZZ_ASSERT(rc == ESNULLP);
        FUZZ_ASSERT(result == NULL);
    } else if (dmax == 0) {
        FUZZ_ASSERT(rc == ESZEROL);
        FUZZ_ASSERT(result == NULL);
    } else if (dmax > RSIZE_MAX_STR || ch > 255) {
        FUZZ_ASSERT(rc == ESLEMAX);
        FUZZ_ASSERT(result == NULL);
    } else {
        /* model: the first (char8_t)ch in dest up to and including the
           NUL, within dmax */
        const char8_t c = (char8_t)ch;
        size_t i;
        for (i = 0; i < dmax; i++)
            if (dest[i] == c || !dest[i])
                break;
        if (i < dmax && dest[i] == c) {
            FUZZ_ASSERT(rc == EOK);
            FUZZ_ASSERT(result == dest + i);
        } else {
            FUZZ_ASSERT(rc == ESNOTFND);
            FUZZ_ASSERT(result == NULL);
        }
        /* bytewise libc model for a terminated dest */
        if (strnlen((const char *)dest, dmax) < dmax) {
            const char *p = strchr((const char *)dest, c);
            FUZZ_ASSERT(p ? result == (const char8_t *)p : result == NULL);
        }
    }

    free(orig);
    free(dest);
#else
    (void)data;
    (void)size;
#endif
    return 0;
}
