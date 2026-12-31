/* libFuzzer harness for ctime_s, see fuzz.h. time_t values around the
   limits, in several timezones; the result is compared to the C standard
   asctime() format of localtime_r(). Also with a known dest size.
   SPDX-License-Identifier: MIT */
#include "fuzz_strcore.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
#ifndef SAFECLIB_DISABLE_IO
    fuzz_in in = {data, size};
    size_t dsz = fuzz_time_dsz(&in);
    rsize_t dmax = fuzz_dmax(&in, dsz, RSIZE_MAX_STR);
    unsigned mode = fuzz_op(&in, 8);
    time_t timer = fuzz_time(&in);
    char *buf = fuzz_str(&in, dsz, fuzz_bool(&in));
    char *orig = fuzz_dup(buf, dsz);
    char *dest = buf;
    const time_t *tp = &timer;
    char expect[64];
    size_t off;
    errno_t rc;

    fuzz_init();
    (void)fuzz_set_tz(&in);
    if (mode == 0)
        dest = NULL;
    if (mode == 1)
        tp = NULL;

    if (mode == 2) {
        /* known dest size, dmax may exceed it */
        if (dmax <= RSIZE_MAX_STR && fuzz_bool(&in))
            dmax += fuzz_size(&in, 4);
        rc = _ctime_s_chk(dest, dmax, tp, dsz);
    } else {
        rc = ctime_s(dest, dmax, tp);
    }

    if (!dest) {
        FUZZ_ASSERT(rc == ESNULLP);
    } else if (dmax < 26) {
        FUZZ_ASSERT(rc == ESLEMIN);
        if (dmax && dsz) /* not into a known empty dest */
            FUZZ_ASSERT(dest[0] == '\0');
        FUZZ_ASSERT_UNCHANGED(orig, dest, 1, dsz);
    } else if (mode != 2 && dmax > RSIZE_MAX_STR) {
        FUZZ_ASSERT(rc == ESLEMAX);
        FUZZ_ASSERT(!memcmp(dest, orig, dsz));
    } else if (mode == 2 && dmax > dsz) {
        /* clears the known dest, resp. the string in it */
        size_t len = dmax > RSIZE_MAX_STR ? dsz : strnlen(orig, dsz);
        FUZZ_ASSERT(rc == (dmax > RSIZE_MAX_STR ? ESLEMAX : EOVERFLOW));
        for (off = 0; off < len; off++)
            FUZZ_ASSERT(dest[off] == '\0');
        FUZZ_ASSERT_UNCHANGED(orig, dest, len, dsz);
    } else {
        if (!tp || timer < 0 || (long long)timer >= FUZZ_MAX_TIME_T) {
            FUZZ_ASSERT(rc == (!tp ? ESNULLP : timer < 0 ? ESLEMIN : ESLEMAX));
            for (off = 0; off < dmax; off++)
                FUZZ_ASSERT(dest[off] == '\0');
        } else {
            struct tm tm;
            size_t len;
            FUZZ_ASSERT(localtime_r(&timer, &tm) != NULL);
            len = (size_t)fuzz_asctime(&tm, expect);
            if (rc == -1) {
                /* the libc refused a 5-digit local year */
                FUZZ_ASSERT(len > 25);
                FUZZ_ASSERT(dest[0] == '\0');
            } else if (len < dmax) {
                FUZZ_ASSERT(rc == EOK);
                FUZZ_ASSERT(!memcmp(dest, expect, len + 1));
            } else {
                FUZZ_ASSERT(rc == ESNOSPC);
                for (off = 0; off < dmax; off++)
                    FUZZ_ASSERT(dest[off] == '\0');
            }
        }
        FUZZ_ASSERT_UNCHANGED(orig, dest, dmax, dsz);
    }

    free(orig);
    free(buf);
#else
    (void)data;
    (void)size;
#endif
    return 0;
}
