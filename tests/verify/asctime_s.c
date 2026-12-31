/* asctime_s: nondet tm members and dmax <= sizeof dest: ESLEMIN for
   dmax < 26 or a member below its range, ESLEMAX above, with the
   clearing, else the 25 char string, and nothing written past dmax.
   The copy loops need VERIFY_UNWIND=28. */
#include "verify.h"
#include "str/strcpy_s.c"
#include "os/asctime_s.c"

int main(void) {
    char dest[27];
    rsize_t dmax = NONDET_UINT(26);
    struct tm tm;
    int small, large;
    size_t i;
    errno_t rc;

    memset(&tm, 0, sizeof(tm));
    tm.tm_sec = NONDET_INT(1);
    tm.tm_min = NONDET_INT(2);
    tm.tm_hour = NONDET_INT(3);
    tm.tm_mday = NONDET_INT(4);
    tm.tm_mon = NONDET_INT(5);
    tm.tm_year = NONDET_INT(106);
    tm.tm_wday = NONDET_INT(0);
    tm.tm_yday = NONDET_INT(154);
    tm.tm_isdst = NONDET_INT(0);
    for (i = 0; i < sizeof(dest); i++)
        dest[i] = 'x';
    ASSUME(dmax <= sizeof(dest));

    rc = asctime_s(dest, dmax, &tm);

    small = tm.tm_year < 0 || tm.tm_mon < 0 || tm.tm_yday < 0 ||
            tm.tm_mday < 1 || tm.tm_wday < 0 || tm.tm_hour < 0 ||
            tm.tm_min < 0 || tm.tm_sec < 0 || tm.tm_isdst < 0;
    large = tm.tm_year > 8099 || tm.tm_mon > 11 || tm.tm_yday > 365 ||
            tm.tm_mday > 31 || tm.tm_wday > 6 || tm.tm_hour > 23 ||
            tm.tm_min > 59 || tm.tm_sec > 60 || tm.tm_isdst > 1;
    if (dmax < 26) {
        assert(rc == ESLEMIN);
        if (dmax)
            assert(dest[0] == '\0');
        for (i = 1; i < sizeof(dest); i++)
            assert(dest[i] == 'x');
        return 0;
    }
    if (small || large) {
        assert(rc == (small ? ESLEMIN : ESLEMAX));
        for (i = 0; i < dmax; i++)
            assert(dest[i] == '\0');
    } else {
        assert(rc == EOK);
        for (i = 0; i < 24; i++)
            assert(dest[i] != '\0');
        assert(dest[24] == '\n' && dest[25] == '\0');
#ifndef VERIFY_NONDET
        assert(!strcmp(dest, "Sun Jun  4 03:02:01 2006\n"));
#endif
    }
    for (i = dmax; i < sizeof(dest); i++)
        assert(dest[i] == 'x');
    return 0;
}
