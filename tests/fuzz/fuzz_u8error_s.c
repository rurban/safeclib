/* libFuzzer harness for u8error_s and u8errorlen_s, see fuzz.h.
   SPDX-License-Identifier: MIT */
#include "fuzz_u8a.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
#ifdef SAFECLIB_ENABLE_U8
    fuzz_in in = {data, size};
    size_t dsz = fuzz_size(&in, FUZZ_MAX_SIZE);
    rsize_t dmax = fuzz_dmax(&in, dsz, RSIZE_MAX_STR);
    unsigned mode = fuzz_op(&in, 8);
    char8_t *buf = fuzz_u8text(&in, dsz, 0, 1);
    char8_t *orig = (char8_t *)fuzz_dup(buf, dsz);
    char8_t *dest = mode == 0 ? NULL : buf;
    errno_t errnum;
    errno_t rc;
    size_t len, off;

    fuzz_init();
    switch (fuzz_op(&in, 4)) {
    case 0: /* any */
        errnum = (errno_t)fuzz_u32(&in);
        break;
    case 1: /* the safeclib errors */
        errnum = ESNULLP + (errno_t)fuzz_index(&in, ESLAST - ESNULLP + 2);
        break;
    default: /* the system errors */
        errnum = (errno_t)fuzz_u8(&in) - 2;
        break;
    }
    len = u8errorlen_s(errnum);

    rc = u8error_s(dest, dmax, errnum);

    if (!dest) {
        FUZZ_ASSERT(rc == ESNULLP);
    } else if (dmax == 0) {
        FUZZ_ASSERT(rc == ESZEROL);
        FUZZ_ASSERT(!memcmp(dest, orig, dsz));
    } else if (dmax > RSIZE_MAX_STR) {
        FUZZ_ASSERT(rc == ESLEMAX);
        FUZZ_ASSERT(!memcmp(dest, orig, dsz));
    } else {
        /* the full message, from a large enough buffer */
        char8_t *full = (char8_t *)malloc(len + 1);
        if (!full)
            abort();
        FUZZ_ASSERT(u8error_s(full, len + 1, errnum) == EOK);
        FUZZ_ASSERT(strlen((const char *)full) == len);
        /* ASCII, which is well-formed UTF-8 */
        FUZZ_ASSERT(u8a_ascii(full, len + 1));
        if (errnum < ESNULLP || errnum > ESLAST)
            FUZZ_ASSERT(!strcmp((const char *)full, strerror(errnum)));
        if (len < dmax) {
            FUZZ_ASSERT(rc == EOK);
            FUZZ_ASSERT(!memcmp(dest, full, len + 1));
            for (off = len; off < dmax; off++)
                FUZZ_ASSERT(dest[off] == '\0');
        } else if (dmax > 3) {
            /* truncated with "..." */
            FUZZ_ASSERT(rc == ESNOSPC);
            FUZZ_ASSERT(!memcmp(dest, full, dmax - 4));
            FUZZ_ASSERT(!memcmp(dest + dmax - 4, "...", 4));
        } else {
            FUZZ_ASSERT(rc == ESLEMIN);
            for (off = 0; off < dmax; off++)
                FUZZ_ASSERT(dest[off] == '\0');
        }
        FUZZ_ASSERT_UNCHANGED(orig, dest, dmax, dsz);
        free(full);
    }

    free(orig);
    free(buf);
#else
    (void)data;
    (void)size;
#endif
    return 0;
}
