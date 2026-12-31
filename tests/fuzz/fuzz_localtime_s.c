/* libFuzzer harness for localtime_s, see fuzz.h. time_t values around the
   limits, in several timezones, compared to localtime_r and with a fixed
   UTC offset to a libc independent civil calendar model.
   SPDX-License-Identifier: MIT */
#include "fuzz_strcore.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    fuzz_in in = {data, size};
    unsigned mode = fuzz_op(&in, 8);
    time_t timer = fuzz_time(&in);
    long gmtoff = fuzz_set_tz(&in);
    const time_t *tp = mode == 1 ? NULL : &timer;
    struct tm tm, orig, model, *dest = mode == 0 ? NULL : &tm, *r;

    fuzz_init();
    memset(&tm, 0x5a, sizeof(tm));
    orig = tm;
    errno = -1;
    r = localtime_s(tp, dest);

    if (!dest || !tp) {
        FUZZ_ASSERT(r == NULL);
        FUZZ_ASSERT(errno == ESNULLP);
        FUZZ_ASSERT(!memcmp(&tm, &orig, sizeof(tm)));
    } else if (timer < 0 || (long long)timer >= FUZZ_MAX_TIME_T) {
        FUZZ_ASSERT(r == NULL);
        FUZZ_ASSERT(errno == EOVERFLOW);
        FUZZ_ASSERT(!memcmp(&tm, &orig, sizeof(tm)));
    } else {
        FUZZ_ASSERT(r == &tm);
        FUZZ_ASSERT(errno == 0);
        FUZZ_ASSERT(localtime_r(&timer, &model) != NULL);
        FUZZ_ASSERT(fuzz_tm_eq(&tm, &model));
        if (gmtoff != LONG_MIN && (long long)timer + gmtoff >= 0) {
            fuzz_civil((long long)timer + gmtoff, &model);
            FUZZ_ASSERT(fuzz_tm_eq(&tm, &model));
#ifdef HAVE_TM_GMTOFF
            FUZZ_ASSERT(tm.tm_gmtoff == gmtoff);
#endif
        }
    }
    return 0;
}
