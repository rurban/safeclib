/* localtime_s: NULL arguments with ESNULLP; any 64-bit timer: NULL with
   EOVERFLOW and dest untouched for negative timers and years >= 10000, else
   dest with errno 0. The result fields are checked natively, esbmc models
   localtime_r nondet. */
#include "verify.h"
#include "os/localtime_s.c"
#include <stdlib.h>

int main(void) {
    time_t timer = (time_t)((unsigned long long)NONDET_UINT(0) << 32 |
                            NONDET_UINT(86400 + 3661));
    int nul = NONDET_INT(0); /* 1: timer, 2: dest NULL */
    struct tm tm, *r;

#ifndef VERIFY_NONDET
    setenv("TZ", "UTC0", 1);
    tzset();
#endif
    memset(&tm, 0x5a, sizeof(tm));
    errno = -1;
    ASSUME(nul >= 0 && nul <= 2);
    r = localtime_s(nul == 1 ? NULL : &timer, nul == 2 ? NULL : &tm);

    if (nul) {
        assert(r == NULL);
        assert(errno == ESNULLP);
        assert(tm.tm_year == 0x5a5a5a5a && tm.tm_mday == 0x5a5a5a5a);
    } else if (timer < 0 || (long long)timer >= MAX_TIME_T_STR) {
        assert(r == NULL);
        assert(errno == EOVERFLOW);
        assert(tm.tm_year == 0x5a5a5a5a && tm.tm_mday == 0x5a5a5a5a);
    } else {
        assert(r == &tm);
        assert(errno == 0);
#ifndef VERIFY_NONDET
        /* in UTC, set natively */
        assert(tm.tm_year == 70 && tm.tm_mon == 0 && tm.tm_mday == 2 &&
               tm.tm_hour == 1 && tm.tm_min == 1 && tm.tm_sec == 1 &&
               tm.tm_wday == 5 && tm.tm_yday == 1);
#endif
    }
    return 0;
}
