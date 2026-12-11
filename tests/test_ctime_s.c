/*------------------------------------------------------------------
 * test_ctime_s
 * File 'os/ctime_s.c'
 * Lines executed:78.57% of 42
 *
 *------------------------------------------------------------------
 */

#include "test_private.h"
#include "safe_lib.h"
#include "safe_str_lib.h"

#if defined(HAVE_CTIME_S) || defined(HAVE_ASCTIME_S)
#define HAVE_NATIVE 1
#else
#define HAVE_NATIVE 0
#endif
#include "test_msvcrt.h"

#define LEN (128)

static char str1[LEN];
int test_ctime_s(void);

#if defined(HAVE___BUILTIN_OBJECT_SIZE) &&                                     \
    !defined(SAFECLIB_DISABLE_CONSTRAINT_HANDLER)
static int h_calls;
static void count_handler(const char *restrict msg, void *restrict ptr,
                          errno_t error) {
    (void)msg;
    (void)ptr;
    (void)error;
    h_calls++;
}
#endif

int test_ctime_s(void) {
    errno_t rc;
    int errs = 0;
    time_t timer;

    timer = time(NULL);

    /*--------------------------------------------------*/
    /* even static we will use the native forceinline ctime_s */
#if defined(_WIN32) && (HAVE_NATIVE)
    use_msvcrt = true;
#endif
    print_msvcrt(use_msvcrt);
#ifndef HAVE_CT_BOS_OVR
    EXPECT_BOS("empty dest")
    rc = ctime_s(NULL, LEN, &timer);
    init_msvcrt(rc == ESNULLP, &use_msvcrt);
    ERR_MSVC(ESNULLP, EINVAL);

    EXPECT_BOS("empty timer")
    rc = ctime_s(str1, LEN, NULL);
    ERR_MSVC(ESNULLP, EINVAL);

    /*--------------------------------------------------*/

    EXPECT_BOS("empty dest or dmax") EXPECT_BOS("dmax underflow")
    rc = ctime_s(str1, 0, &timer);
    ERR_MSVC(ESLEMIN, EINVAL);

    EXPECT_BOS("dmax underflow")
    rc = ctime_s(str1, 25, &timer);
    ERR_MSVC(ESLEMIN, EINVAL);

    EXPECT_BOS("dest overflow")
    rc = ctime_s(str1, RSIZE_MAX_STR + 1, &timer);
    ERR_MSVC(ESLEMAX, 0);
#endif

    /*--------------------------------------------------*/

    timer = 0;
    rc = ctime_s(str1, LEN, &timer);
    if (use_msvcrt && rc == EINVAL)
        ;
    else {
        ERR(EOK);
    }

    timer = -1;
    rc = ctime_s(str1, LEN, &timer);
    ERR_MSVC(ESLEMIN, EINVAL);

    {
        struct tm *tm = gmtime(&timer);
        if (!tm) {
            printf("gmtime() failed\n");
            return errs + 1;
        }
        /* memset(tm, 0, sizeof(struct tm)); */
        if (sizeof(time_t) < 8) {
            /* year 10000, ie 313392063599L would overflow on 32bit */
            timer = 0x7fffffff;
        } else {
            tm->tm_year = 10000;
            timer = mktime(tm);
            debug_printf("year 10000 = %ld\n", (long)timer);
            if (timer != -1)
                timer++;
        }
#ifdef BSD_OR_DARWIN_LIKE
        /* leak needs to be supressed, darwin valgrind bug */
#endif
    }

    /* eg. 313360441200L */
    rc = ctime_s(str1, LEN, &timer);
    if (timer == -1) {
        ERR_MSVC(ESLEMIN, EINVAL);
    } else {
        ERR_MSVC(ESLEMAX, 0);
    }
    /*
    #ifndef HAVE_MINGW32
        ERR(ESLEMAX);
    #else
        ERR(0);
    #endif
    */

    /* exactly the year 10000, resp. the max. with a 32bit time_t */
    timer = (time_t)(sizeof(time_t) < 8 ? 0x7fffffffLL : 253402300800LL);
    rc = ctime_s(str1, LEN, &timer);
    ERR_MSVC(ESLEMAX, 0);

#if (defined(SIZEOF_TIME_T) && SIZEOF_TIME_T >= 8) || defined(__LP64__) ||     \
    defined(_WIN64)
    /* 2038-01-19, not representable with a 32bit time_t */
    timer = (time_t)0x80000000LL;
    rc = ctime_s(str1, LEN, &timer);
    ERR(EOK);
#endif

    /*--------------------------------------------------*/

    /* just big enough: 25 chars + \0 */
    timer = 0;
    rc = ctime_s(str1, 26, &timer);
    if (!(use_msvcrt && rc == EINVAL)) {
        ERR(EOK);
        if (strlen(str1) != 25) {
            debug_printf("%s %u  wrong length %d\n", __FUNCTION__, __LINE__,
                         (int)strlen(str1));
            errs++;
        }
        if (str1[24] != '\n') { /* timezone independent */
            debug_printf("%s %u  wrong result %s\n", __FUNCTION__, __LINE__,
                         str1);
            errs++;
        }
    }

    /*--------------------------------------------------*/

#if defined(HAVE___BUILTIN_OBJECT_SIZE) &&                                     \
    !defined(SAFECLIB_DISABLE_CONSTRAINT_HANDLER)
    /* known dest size, larger than RSIZE_MAX_STR: no constraint violation */
    if (!use_msvcrt) {
        static char big[RSIZE_MAX_STR + 8];
        constraint_handler_t prev = set_str_constraint_handler_s(count_handler);

        h_calls = 0;
        memset(big, 'X', sizeof(big));
        timer = 0;
        rc = ctime_s(big, sizeof(big), &timer);
        ERR(EOK);
        if (strlen(big) != 25 || big[24] != '\n') {
            debug_printf("%s %u  wrong result %s\n", __FUNCTION__, __LINE__,
                         big);
            errs++;
        }
        if (h_calls) {
            debug_printf("%s %u  handler called\n", __FUNCTION__, __LINE__);
            errs++;
        }
        set_str_constraint_handler_s(prev);
    }

    /*--------------------------------------------------*/
#endif

    /* dest is cleared on a constraint violation */
    if (!use_msvcrt) {
        static volatile size_t hsz = 26;
        static volatile rsize_t small = 25;
        time_t *volatile ntimer = NULL;
        char *hp = (char *)malloc(hsz);

        if (!hp) {
            return errs + 1;
        }
        memset(hp, 'S', 26);
        timer = -1;
        rc = ctime_s(hp, 26, &timer);
        ERR(ESLEMIN);
        CHECK_SLACK(hp, 26);

        memset(hp, 'S', 26);
        timer = (time_t)(sizeof(time_t) < 8 ? 0x7fffffffLL : 253402300800LL);
        rc = ctime_s(hp, 26, &timer);
        ERR(ESLEMAX);
        CHECK_SLACK(hp, 26);

        memset(hp, 'S', 26);
        rc = ctime_s(hp, 26, ntimer);
        ERR(ESNULLP);
        CHECK_SLACK(hp, 26);

        memset(hp, 'S', 26);
        timer = 0;
        rc = ctime_s(hp, small, &timer);
        ERR(ESLEMIN);
        EXPNULL(hp);
        free(hp);
    }

    /*--------------------------------------------------*/

    /* unknown dest size: dmax > RSIZE_MAX_STR */
    if (!use_msvcrt) {
        static volatile size_t hsz = 32;
        char *hp = (char *)malloc(hsz);

        if (!hp) {
            return errs + 1;
        }
        strcpy(hp, "ab");
        timer = 0;
        rc = ctime_s(hp, RSIZE_MAX_STR + 1, &timer);
        ERR(ESLEMAX);
        if (strcmp(hp, "ab") != 0) { /* not touched */
            errs++;
        }
        free(hp);
    }

    /*--------------------------------------------------*/

    return (errs);
}

int main(void) { return (test_ctime_s()); }
