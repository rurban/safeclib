/* libFuzzer harness for asctime_s, see fuzz.h. struct tm fields mostly
   in range, else out of range; the result is compared to the C standard
   asctime() format. Also with a known dest size.
   SPDX-License-Identifier: MIT */
#include "fuzz_strcore.h"

/* in [0, n) mostly, else out of range */
static int fuzz_field(fuzz_in *in, int lo, int n) {
    switch (fuzz_op(in, 16)) {
    case 0:
        return lo - 1 - (int)fuzz_size(in, 3);
    case 1:
        return lo + n + (int)fuzz_size(in, 3);
    case 2:
        return (int)fuzz_u32(in);
    default:
        return lo + (int)fuzz_index(in, (size_t)n);
    }
}

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
#ifndef SAFECLIB_DISABLE_IO
    fuzz_in in = {data, size};
    size_t dsz = fuzz_time_dsz(&in);
    rsize_t dmax = fuzz_dmax(&in, dsz, RSIZE_MAX_STR);
    unsigned mode = fuzz_op(&in, 8);
    char *buf = fuzz_str(&in, dsz, fuzz_bool(&in));
    char *orig = fuzz_dup(buf, dsz);
    char *dest = buf;
    struct tm tm;
    const struct tm *tmp = &tm;
    char expect[64];
    int small, large;
    size_t off;
    errno_t rc;

    fuzz_init();
    memset(&tm, 0, sizeof(tm));
    tm.tm_sec = fuzz_field(&in, 0, 61);
    tm.tm_min = fuzz_field(&in, 0, 60);
    tm.tm_hour = fuzz_field(&in, 0, 24);
    tm.tm_mday = fuzz_field(&in, 1, 31);
    tm.tm_mon = fuzz_field(&in, 0, 12);
    tm.tm_year = fuzz_field(&in, 0, 8100);
    tm.tm_wday = fuzz_field(&in, 0, 7);
    tm.tm_yday = fuzz_field(&in, 0, 366);
    tm.tm_isdst = fuzz_field(&in, 0, 2);
#ifdef HAVE_TM_GMTOFF
    tm.tm_gmtoff = fuzz_field(&in, -1036800, 2 * 1036800 + 1);
#endif
    small = tm.tm_year < 0 || tm.tm_mon < 0 || tm.tm_yday < 0 ||
            tm.tm_mday < 1 || tm.tm_wday < 0 || tm.tm_hour < 0 ||
            tm.tm_min < 0 || tm.tm_sec < 0 || tm.tm_isdst < 0
#ifdef HAVE_TM_GMTOFF
            || tm.tm_gmtoff < -1036800
#endif
        ;
    large = tm.tm_year > 8099 || tm.tm_mon > 11 || tm.tm_yday > 365 ||
            tm.tm_mday > 31 || tm.tm_wday > 6 || tm.tm_hour > 23 ||
            tm.tm_min > 59 || tm.tm_sec > 60 || tm.tm_isdst > 1
#ifdef HAVE_TM_GMTOFF
            || tm.tm_gmtoff > 1036800
#endif
        ;
    if (mode == 0)
        dest = NULL;
    if (mode == 1)
        tmp = NULL;

    if (mode == 2) {
        /* known dest size, dmax may exceed it */
        if (dmax <= RSIZE_MAX_STR && fuzz_bool(&in))
            dmax += fuzz_size(&in, 4);
        rc = _asctime_s_chk(dest, dmax, tmp, dsz);
    } else {
        rc = asctime_s(dest, dmax, tmp);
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
        if (!tmp || small || large) {
            FUZZ_ASSERT(rc == (!tmp ? ESNULLP : small ? ESLEMIN : ESLEMAX));
            for (off = 0; off < dmax; off++)
                FUZZ_ASSERT(dest[off] == '\0');
        } else {
            size_t len = (size_t)fuzz_asctime(&tm, expect);
            FUZZ_ASSERT(len == 25);
            FUZZ_ASSERT(rc == EOK);
            FUZZ_ASSERT(!memcmp(dest, expect, len + 1));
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
