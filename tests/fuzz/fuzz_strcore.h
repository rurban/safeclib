/* Shared models for the strerror_s and time harnesses in tests/fuzz/.
 *
 * Copyright (c) 2026 Reini Urban
 * SPDX-License-Identifier: MIT
 */
#ifndef FUZZ_STRCORE_H
#define FUZZ_STRCORE_H

#include "fuzz.h"
#include <limits.h>
#include <stdint.h>
#include <time.h>

/* an errnum: mostly the safeclib codes and the system errno range */
static inline errno_t fuzz_errnum(fuzz_in *in) {
    switch (fuzz_op(in, 5)) {
    case 0:
    case 1:
        return ESNULLP - 1 + (errno_t)fuzz_index(in, ESLAST - ESNULLP + 3);
    case 2:
        return (errno_t)fuzz_index(in, 140);
    case 3:
        return -(errno_t)fuzz_index(in, 5) - 1;
    default:
        return (errno_t)fuzz_u32(in);
    }
}

/* the message strerror_s and strerrorlen_s return for errnum */
static inline const char *fuzz_errmsg(errno_t errnum) {
    static const char *const msgs[] = {"null ptr",
                                       "length is zero",
                                       "length is below min",
                                       "length exceeds RSIZE_MAX",
                                       "overlap undefined",
                                       "empty string",
                                       "not enough space",
                                       "unterminated string",
                                       "no difference",
                                       "not found",
                                       "wrong size"};
    if (errnum >= ESNULLP && errnum <= ESLAST)
        return msgs[errnum - ESNULLP];
    return strerror(errnum);
}

/* the largest time_t with a 4-digit year, as in safeclib_private.h */
#if (defined(SIZEOF_TIME_T) && SIZEOF_TIME_T >= 8) ||                          \
    (!defined(SIZEOF_TIME_T) &&                                                \
     (defined(__LP64__) || defined(_WIN64) || defined(__USE_TIME_BITS64)))
#define FUZZ_MAX_TIME_T (253402300800LL)
#else
#define FUZZ_MAX_TIME_T (0x7fffffffLL)
#endif

/* a time_t: around 0, around the year 10000 limit, within it, or raw */
static inline time_t fuzz_time(fuzz_in *in) {
    switch (fuzz_op(in, 4)) {
    case 0:
        return (time_t)(int16_t)fuzz_u16(in);
    case 1:
        return (time_t)(FUZZ_MAX_TIME_T + (int16_t)fuzz_u16(in));
    case 2:
        return (time_t)(((uint64_t)fuzz_u32(in) << 32 | fuzz_u32(in)) %
                        (uint64_t)FUZZ_MAX_TIME_T);
    default:
        return (time_t)((uint64_t)fuzz_u32(in) << 32 | fuzz_u32(in));
    }
}

/* the UTC calendar time of t >= 0, independent of the libc: H. Hinnant's
   days_from_civil inverse */
static inline void fuzz_civil(long long t, struct tm *tm) {
    static const int cum[12] = {0,   31,  59,  90,  120, 151,
                                181, 212, 243, 273, 304, 334};
    long long days = t / 86400, secs = t % 86400;
    long long z, era, doe, yoe, y, doy, mp;
    int m, d, leap;

    memset(tm, 0, sizeof(*tm));
    tm->tm_hour = (int)(secs / 3600);
    tm->tm_min = (int)(secs / 60 % 60);
    tm->tm_sec = (int)(secs % 60);
    tm->tm_wday = (int)((4 + days) % 7); /* 1970-01-01 was a Thursday */
    z = days + 719468;
    era = z / 146097;
    doe = z - era * 146097;
    yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    y = yoe + era * 400;
    doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    mp = (5 * doy + 2) / 153;
    d = (int)(doy - (153 * mp + 2) / 5 + 1);
    m = (int)(mp < 10 ? mp + 3 : mp - 9);
    if (m <= 2)
        y++;
    leap = (y % 4 == 0 && y % 100 != 0) || y % 400 == 0;
    tm->tm_year = (int)(y - 1900);
    tm->tm_mon = m - 1;
    tm->tm_mday = d;
    tm->tm_yday = cum[m - 1] + d - 1 + (leap && m > 2);
}

/* the C standard asctime() format, for tm_wday and tm_mon in range.
   Returns the length. */
static inline int fuzz_asctime(const struct tm *tm, char buf[64]) {
    static const char wday[7][4] = {"Sun", "Mon", "Tue", "Wed",
                                    "Thu", "Fri", "Sat"};
    static const char mon[12][4] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                    "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
    return snprintf(buf, 64, "%.3s %.3s%3d %.2d:%.2d:%.2d %d\n",
                    wday[tm->tm_wday], mon[tm->tm_mon], tm->tm_mday,
                    tm->tm_hour, tm->tm_min, tm->tm_sec, 1900 + tm->tm_year);
}

/* a dest size: mostly around 26, sometimes >= 120 where the libc writes
   directly into dest */
static inline size_t fuzz_time_dsz(fuzz_in *in) {
    if (fuzz_op(in, 4) == 0)
        return 110 + fuzz_size(in, 20);
    return fuzz_size(in, 40);
}

/* the fields of a and b are equal */
static inline int fuzz_tm_eq(const struct tm *a, const struct tm *b) {
    return a->tm_sec == b->tm_sec && a->tm_min == b->tm_min &&
           a->tm_hour == b->tm_hour && a->tm_mday == b->tm_mday &&
           a->tm_mon == b->tm_mon && a->tm_year == b->tm_year &&
           a->tm_wday == b->tm_wday && a->tm_yday == b->tm_yday &&
           a->tm_isdst == b->tm_isdst;
}

/* select a TZ without zoneinfo file access: UTC, fixed offsets up to
   +-14h, and one with DST rules */
static inline long fuzz_set_tz(fuzz_in *in) {
    static const char *const tzs[] = {"UTC0", "<+14>-14", "<-12>12",
                                      "EST5EDT,M3.2.0,M11.1.0"};
    static const long offs[] = {0, 14 * 3600, -12 * 3600, LONG_MIN};
    static int last = -1;
    int i = (int)fuzz_op(in, 4);
    if (i != last) {
        setenv("TZ", tzs[i], 1);
        tzset();
        last = i;
    }
    return offs[i]; /* LONG_MIN: not a fixed offset */
}

/* qsort_s and bsearch_s: elements of size bytes, compared by the bytes
   [keyoff, keyoff + keylen), ascending or descending, through the
   context. The comparator checks the context and that it only gets
   elements of the array, or the key. */
#define FUZZ_SORT_MAGIC 0x5afec0deU
typedef struct {
    unsigned magic;
    const uint8_t *base;
    const void *key;
    size_t nmemb, size, keyoff, keylen;
    int desc, scale;
    unsigned long calls;
} fuzz_sort_ctx;

static inline int fuzz_sort_model(const fuzz_sort_ctx *c, const void *a,
                                  const void *b) {
    int r = c->keylen ? memcmp((const uint8_t *)a + c->keyoff,
                               (const uint8_t *)b + c->keyoff, c->keylen)
                      : 0;
    r = r < 0 ? -1 : r > 0;
    return c->desc ? -r : r;
}

static inline void fuzz_sort_elem(const fuzz_sort_ctx *c, const void *p) {
    size_t off = (size_t)((const uint8_t *)p - c->base);
    FUZZ_ASSERT((const uint8_t *)p >= c->base);
    FUZZ_ASSERT(c->size ? off % c->size == 0 && off / c->size < c->nmemb
                        : off == 0);
}

static inline int fuzz_sort_cmp(const void *a, const void *b, void *context) {
    fuzz_sort_ctx *c = (fuzz_sort_ctx *)context;
    FUZZ_ASSERT(c && c->magic == FUZZ_SORT_MAGIC);
    if (a != c->key)
        fuzz_sort_elem(c, a);
    fuzz_sort_elem(c, b);
    c->calls++;
    return fuzz_sort_model(c, a, b) * c->scale;
}

/* the element size: small, sometimes beyond the 256 byte chunk of the
   element swaps */
static inline size_t fuzz_sort_size(fuzz_in *in) {
    static const size_t sizes[] = {0, 1, 2, 3, 4, 5, 7, 8, 16, 260};
    return sizes[fuzz_op(in, sizeof(sizes) / sizeof(*sizes))];
}

/* the comparison key within an element and its scale */
static inline void fuzz_sort_init(fuzz_in *in, fuzz_sort_ctx *c,
                                  const uint8_t *base, size_t nmemb,
                                  size_t size) {
    static const int scales[] = {1, 7, 1000, INT_MAX};
    memset(c, 0, sizeof(*c));
    c->magic = FUZZ_SORT_MAGIC;
    c->base = base;
    c->nmemb = nmemb;
    c->size = size;
    c->keyoff = fuzz_index(in, size);
    c->keylen = size ? fuzz_size(in, size - c->keyoff) : 0;
    c->desc = fuzz_bool(in);
    c->scale = scales[fuzz_op(in, 4)];
}

/* stable insertion sort of the elements by the model, an O(n^2) oracle */
static inline void fuzz_sort_ref(const fuzz_sort_ctx *c, uint8_t *base,
                                 int bytes) {
    uint8_t tmp[260];
    size_t i, j, size = c->size;
    for (i = 1; i < c->nmemb; i++) {
        memcpy(tmp, base + i * size, size);
        for (j = i; j > 0; j--) {
            const uint8_t *prev = base + (j - 1) * size;
            int r =
                bytes ? memcmp(prev, tmp, size) : fuzz_sort_model(c, prev, tmp);
            if (r <= 0)
                break;
            memcpy(base + j * size, prev, size);
        }
        memcpy(base + j * size, tmp, size);
    }
}

#endif /* FUZZ_STRCORE_H */
