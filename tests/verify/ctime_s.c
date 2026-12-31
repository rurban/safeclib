/* ctime_s: any 64-bit timer and dmax <= sizeof dest: ESLEMIN for
   dmax < 26 or a negative timer, ESLEMAX from the year 10000 on, with the
   clearing, else the 25 char string (or -1 from the libc), and nothing
   written past dmax. The copy loops need VERIFY_UNWIND=28. */
#include "verify.h"
#include "str/strcpy_s.c"
#include "os/ctime_s.c"
#include <stdlib.h>

int main(void) {
    char dest[27];
    rsize_t dmax = NONDET_UINT(26);
    time_t timer = (time_t)((unsigned long long)NONDET_UINT(0) << 32 |
                            NONDET_UINT(1149390121));
    size_t i;
    errno_t rc;

#ifndef VERIFY_NONDET
    setenv("TZ", "UTC0", 1);
    tzset();
#endif
    for (i = 0; i < sizeof(dest); i++)
        dest[i] = 'x';
    ASSUME(dmax <= sizeof(dest));

    rc = ctime_s(dest, dmax, &timer);

    if (dmax < 26) {
        assert(rc == ESLEMIN);
        if (dmax)
            assert(dest[0] == '\0');
        for (i = 1; i < sizeof(dest); i++)
            assert(dest[i] == 'x');
        return 0;
    }
    if (timer < 0 || (long long)timer >= MAX_TIME_T_STR) {
        assert(rc == (timer < 0 ? ESLEMIN : ESLEMAX));
        for (i = 0; i < dmax; i++)
            assert(dest[i] == '\0');
    } else if (rc == -1) {
        assert(dest[0] == '\0');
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
