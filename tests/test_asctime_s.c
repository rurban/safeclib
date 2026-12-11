/*------------------------------------------------------------------
 * test_asctime_s
 * File 'os/asctime_s.c'
 * Lines executed:81.25% of 48
 *
 *------------------------------------------------------------------
 */

#include "test_private.h"
#include "safe_lib.h"
#include "safe_str_lib.h"

#ifdef HAVE_ASCTIME_S
#define HAVE_NATIVE 1
#else
#define HAVE_NATIVE 0
#endif
#include "test_msvcrt.h"

#define LEN (128)

static char str1[LEN];
int test_asctime_s(void);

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

int test_asctime_s(void) {
    errno_t rc;
    int errs = 0;
    int old;
    int ind;
    int len;
    struct tm *tm;
    const time_t timet = 20000000;
    char *str2;

    tm = gmtime(&timet);

    /*--------------------------------------------------*/
    /* even static we might use the native forceinline asctime_s */
#if defined(_WIN32) && (HAVE_NATIVE)
    use_msvcrt = true;
#endif
    print_msvcrt(use_msvcrt);
#ifndef HAVE_CT_BOS_OVR
    EXPECT_BOS("empty dest")
    rc = asctime_s(NULL, LEN, tm);
    init_msvcrt(rc == ESNULLP, &use_msvcrt);
    ERR_MSVC(ESNULLP, EINVAL);

    EXPECT_BOS("empty tm")
    rc = asctime_s(str1, LEN, NULL);
    ERR_MSVC(ESNULLP, EINVAL);

    /*--------------------------------------------------*/

    EXPECT_BOS("empty dest or dmax") EXPECT_BOS("dmax underflow")
    rc = asctime_s(str1, 0, tm);
    ERR_MSVC(ESLEMIN, EINVAL);

    EXPECT_BOS("dmax underflow")
    rc = asctime_s(str1, 25, tm);
    ERR_MSVC(ESLEMIN, EINVAL);

    EXPECT_BOS("dest overflow")
    rc = asctime_s(str1, RSIZE_MAX_STR + 1, tm);
    ERR_MSVC(ESLEMAX, 0);
#endif

    /*--------------------------------------------------*/

#define TM_RANGE(memb, mmin, mmax)                                             \
    old = tm->tm_##memb;                                                       \
    tm->tm_##memb = mmin - 1;                                                  \
    rc = asctime_s(str1, LEN, tm);                                             \
    ERR_MSVC(ESLEMIN, EINVAL);                                                 \
                                                                               \
    tm->tm_##memb = mmax + 1;                                                  \
    rc = asctime_s(str1, LEN, tm);                                             \
    ERR_MSVC(ESLEMAX, EINVAL);                                                 \
                                                                               \
    tm->tm_##memb = mmin;                                                      \
    rc = asctime_s(str1, LEN, tm);                                             \
    ERR(EOK);                                                                  \
    tm->tm_##memb = mmax;                                                      \
    rc = asctime_s(str1, LEN, tm);                                             \
    tm->tm_##memb = old;                                                       \
    ERR(EOK)

#ifndef HAVE_MINGW32
    TM_RANGE(sec, 0, 60);
#endif
    TM_RANGE(min, 0, 59);
    TM_RANGE(hour, 0, 23);

    if (use_msvcrt) {
        old = tm->tm_mday;
        tm->tm_mday = 0;
        rc = asctime_s(str1, LEN, tm);
        tm->tm_mday = old;
    }
    TM_RANGE(mday, 1, 31);

    TM_RANGE(mon, 0, 11);
    if (!use_msvcrt) {
        TM_RANGE(year, 0, 8099);
        TM_RANGE(wday, 0, 6);
        TM_RANGE(yday, 0, 365);
        TM_RANGE(isdst, 0, 1);
    }

    /* stack buffer branch */
    tm = gmtime(&timet);
    tm->tm_year = 0;
    rc = asctime_s(str1, 40, tm);
    ERR(EOK);
    len = strlen(str1);
    CHECK_SLACK(&str1[len], 40 - len);

    /* darwin asctime_r overflows >= 8100 */
    for (ind = 8090; ind <= 8200; ind++) {
        tm->tm_year = ind;
        rc = asctime_s(str1, 40, tm);
        if (rc == -1) {
            ERR(EOK);
            debug_printf("year %d => %d ", ind, rc);
        }
    }

    /*--------------------------------------------------*/

    tm = gmtime(&timet);
    rc = asctime_s(str1, 40, tm);
    str2 = asctime(tm);
    EXPSTR(str1, str2);
    len = strlen(str1);
    CHECK_SLACK(&str1[len], 40 - len);

    /*--------------------------------------------------*/

#if defined(HAVE___BUILTIN_OBJECT_SIZE) &&                                     \
    !defined(SAFECLIB_DISABLE_CONSTRAINT_HANDLER)
    /* known dest size, larger than RSIZE_MAX_STR: no constraint violation */
    if (!use_msvcrt) {
        static char big[RSIZE_MAX_STR + 8];
        constraint_handler_t prev = set_str_constraint_handler_s(count_handler);

        h_calls = 0;
        memset(big, 'X', sizeof(big));
        rc = asctime_s(big, sizeof(big), tm);
        ERR(EOK);
        EXPSTR(big, str2);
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
        struct tm *volatile ntm = NULL;
        char *hp = (char *)malloc(hsz);

        if (!hp) {
            return errs + 1;
        }
        memset(hp, 'S', 26);
        old = tm->tm_year;
        tm->tm_year = 9000;
        rc = asctime_s(hp, 26, tm);
        tm->tm_year = old;
        ERR(ESLEMAX);
        CHECK_SLACK(hp, 26);

        memset(hp, 'S', 26);
        old = tm->tm_mday;
        tm->tm_mday = 0;
        rc = asctime_s(hp, 26, tm);
        tm->tm_mday = old;
        ERR(ESLEMIN);
        CHECK_SLACK(hp, 26);

        memset(hp, 'S', 26);
        rc = asctime_s(hp, 26, ntm);
        ERR(ESNULLP);
        CHECK_SLACK(hp, 26);

        memset(hp, 'S', 26);
        rc = asctime_s(hp, small, tm);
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
        rc = asctime_s(hp, RSIZE_MAX_STR + 1, tm);
        ERR(ESLEMAX);
        if (strcmp(hp, "ab") != 0) { /* not touched */
            errs++;
        }
        free(hp);
    }

    /*--------------------------------------------------*/

    return (errs);
}

int main(void) { return (test_asctime_s()); }
