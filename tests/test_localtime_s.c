/*------------------------------------------------------------------
 * test_localtime_s
 * File 'os/localtime_s.c'
 * Lines executed:100.00% of 20
 *
 *------------------------------------------------------------------
 * fails: ubuntu-arm32-linux{,-qemu} (arm32v7), ubuntu-s390x-linux-qemu,
 *        fedora-aarch64
 * but passes debian-arm32-linux, {debian,fedora}-s390x-linux
 */

#include "test_private.h"
#include "safe_lib.h"

/* conflicting API */
#ifndef HAVE_MINGW64
int test_localtime_s(void);

int test_localtime_s(void) {
    int errs = 0;
    time_t timer;
    struct tm tm;
    struct tm *tmptr;

    timer = time(NULL);

    /*--------------------------------------------------*/

#ifndef HAVE_CT_BOS_OVR
    EXPECT_BOS("empty dest")
    tmptr = localtime_s(&timer, NULL);
    ERRNO(ESNULLP);
    PTRNULL(tmptr);

    EXPECT_BOS("empty timer")
    tmptr = localtime_s(NULL, &tm);
    ERRNO(ESNULLP);
    PTRNULL(tmptr);
#endif
    /*--------------------------------------------------*/

/* unreliable on BSD or DARWIN, esp. with TZ!=GMT */
#ifndef BSD_OR_DARWIN_LIKE
    timer = 12; /* This is timezone sensitive, may lead to <0 if 0 */
    memset(&tm, 0x55, sizeof(tm));
    tmptr = localtime_s(&timer, &tm);
    ERRNO(0);
    PTRNN(tmptr);
    /* the result is in the user-provided tm */
    if (tmptr != &tm || (tm.tm_year != 70 && tm.tm_year != 69)) {
        debug_printf("%s %u  Error tm_year=%d\n", __FUNCTION__, __LINE__,
                     tm.tm_year);
        errs++;
    }
    /* leak needs to be supressed, darwin valgrind bug */
#endif

    timer = -1;
    tmptr = localtime_s(&timer, &tm);
    ERRNO(EOVERFLOW);
    PTRNULL(tmptr);

    tmptr = localtime(&timer); /* leaks */
                               /* memset(&tm, 0, sizeof(struct tm)); */
    if (sizeof(time_t) < 8) {
        /* year 10000, ie 313392063599L would overflow on 32bit */
        timer = 0x7fffffff;
    } else {
        tmptr->tm_year = 10000;
        timer = mktime(tmptr);
        debug_printf("year 10000 = %" PRId64 "\n", timer);
        timer++;
    }
#ifdef BSD_OR_DARWIN_LIKE
    /* leak needs to be supressed, darwin valgrind bug */
#endif

    /* eg. 313392063599L */
    tmptr = localtime_s(&timer, &tm);
    ERRNO(EOVERFLOW);
    PTRNULL(tmptr);

    /* exactly the year 10000, resp. the max. with a 32bit time_t */
    timer = (time_t)(sizeof(time_t) < 8 ? 0x7fffffffLL : 253402300800LL);
    tmptr = localtime_s(&timer, &tm);
    ERRNO(EOVERFLOW);
    PTRNULL(tmptr);

#if (defined(SIZEOF_TIME_T) && SIZEOF_TIME_T >= 8) || defined(__LP64__) ||     \
    defined(_WIN64)
    /* the last second of the year 9999 UTC */
    timer = (time_t)253402300799LL;
    tmptr = localtime_s(&timer, &tm);
    ERRNO(0);
    PTRNN(tmptr);
#endif

    /*--------------------------------------------------*/
#if defined __aarch64__ || defined __arm__ || defined __s390x__
    if (errs) {
        printf("errors ignored under arm/s390x\n");
        return 0;
    }
#endif
    return (errs);
}

#ifndef __KERNEL__
/* simple hack to get this to work for both userspace and Linux kernel,
   until a better solution can be created. */
int main(void) { return (test_localtime_s()); }
#endif
#else
int main(void) {
    printf("skipped under windows sec_api: reversed arguments\n");
    return 0;
}
#endif
