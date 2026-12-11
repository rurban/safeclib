/*------------------------------------------------------------------
 * test_wcscmp_s
 * File 'wcscmp_s.c'
 * Lines executed:100.00% of 29
 *
 *------------------------------------------------------------------
 */

#include "test_private.h"
#include <stdlib.h>
#include "safe_str_lib.h"

#define sgn(i) ((i) > 0 ? 1 : ((i) < 0 ? -1 : 0))

/* asan or some cross-compilers flat them to signum -1,0,1 only */
#define RELAXEDCMP()                                                           \
    std_ind = wcscmp(str1, str2);                                              \
    if (ind != std_ind) {                                                      \
        printf("%s %u  ind=%d  relaxed wcscmp()=%d  rc=%d \n", __FUNCTION__,   \
               __LINE__, ind, std_ind, rc);                                    \
        if (sgn(ind) != std_ind) {                                             \
            printf("%s %u  sgn(ind)=%d  std_ind=%d  rc=%d \n", __FUNCTION__,   \
                   __LINE__, sgn(ind), std_ind, rc);                           \
            errs++;                                                            \
        }                                                                      \
    }

#if defined(__has_feature)
#if __has_feature(address_sanitizer)
#define STDCMP() RELAXEDCMP()
#endif
#endif

#if !defined(STDCMP)
#if defined(HAVE_STRCMP)
#define STDCMP()                                                               \
    std_ind = wcscmp(str1, str2);                                              \
    if (ind != std_ind) {                                                      \
        printf("%s %u  ind=%d  std_ind=%d  rc=%d \n", __FUNCTION__, __LINE__,  \
               ind, std_ind, rc);                                              \
        errs++;                                                                \
    }
#else
#define STDCMP()                                                               \
    debug_printf("%s %u  have no wcscmp()\n", __FUNCTION__, __LINE__);
#endif
#endif

#define LEN (128)

static wchar_t str1[LEN];
static wchar_t str2[LEN];
int test_wcscmp_s(void);

int test_wcscmp_s(void) {
    errno_t rc;
    int ind;
    int std_ind;
    int errs = 0;

    /*--------------------------------------------------*/

#ifndef HAVE_CT_BOS_OVR
    EXPECT_BOS("empty dest")
    rc = wcscmp_s(NULL, LEN, str2, LEN, &ind);
    ERR(ESNULLP)
    INDZERO()

    EXPECT_BOS("empty src")
    rc = wcscmp_s(str1, LEN, NULL, LEN, &ind);
    ERR(ESNULLP)
    INDZERO()

    EXPECT_BOS("empty resultp")
    rc = wcscmp_s(str1, LEN, str2, LEN, NULL);
    ERR(ESNULLP)

    EXPECT_BOS("empty dest or dmax")
    rc = wcscmp_s(str1, 0, str2, LEN, &ind);
    ERR(ESZEROL)
    INDZERO()

    EXPECT_BOS("empty src or smax")
    rc = wcscmp_s(str1, LEN, str2, 0, &ind);
    ERR(ESZEROL)
    INDZERO()

    EXPECT_BOS("dest overflow")
    rc = wcscmp_s(str1, RSIZE_MAX_STR + 1, str2, LEN, &ind);
    ERR(ESLEMAX)
    INDZERO()

    EXPECT_BOS("src overflow")
    rc = wcscmp_s(str1, LEN, str2, RSIZE_MAX_STR + 1, &ind);
    ERR(ESLEMAX)
    INDZERO()

#ifdef HAVE___BUILTIN_OBJECT_SIZE
    EXPECT_BOS("dest overflow")
    rc = wcscmp_s(str1, LEN + 1, str2, LEN, &ind);
    ERR(EOVERFLOW);
    INDZERO()

    EXPECT_BOS("src overflow")
    rc = wcscmp_s(str1, LEN, str2, LEN + 1, &ind);
    ERR(EOVERFLOW)
    INDZERO()
#endif

#endif

    /*--------------------------------------------------*/

    str1[0] = L'\0';
    str2[0] = L'\0';

    rc = wcscmp_s(str1, LEN, str2, LEN, &ind);
    ERR(EOK)
    INDZERO()

    STDCMP()

    /*--------------------------------------------------*/

    wcscpy(str1, L"keep it simple");
    wcscpy(str2, L"keep it simple");

    rc = wcscmp_s(str1, 5, str2, LEN, &ind);
    ERR(EOK)
    INDZERO()

    /*--------------------------------------------------*/

    /*   K - k ==  -32  */
    wcscpy(str1, L"Keep it simple");
    wcscpy(str2, L"keep it simple");

    rc = wcscmp_s(str1, LEN, str2, LEN, &ind);
    ERR(EOK)
    INDCMP(!= (-32))
    /* sgn with -m32 or cross on linux */
    RELAXEDCMP()

    /*--------------------------------------------------*/

    /*   p - P ==  32  */
    wcscpy(str1, L"keep it simple");
    wcscpy(str2, L"keeP it simple");

    rc = wcscmp_s(str1, LEN, str2, LEN, &ind);
    ERR(EOK)
    INDCMP(!= 32)
    /* sgn with -m32 or cross on linux */
    RELAXEDCMP()

    /*--------------------------------------------------*/

    wcscpy(str1, L"keep it simple");

    rc = wcscmp_s(str1, LEN, str1, LEN, &ind);
    ERR(EOK)
    INDZERO()
    /* be sure the results are the same as wcscmp. */
    std_ind = wcscmp(str1, str1);
    if (ind != std_ind) {
        printf("%s %u  ind=%d  std_ind=%d  rc=%d \n", __FUNCTION__, __LINE__,
               ind, std_ind, rc);
    }

    /*--------------------------------------------------*/

    wcscpy(str1, L"keep it simplified");
    wcscpy(str2, L"keep it simple");

    rc = wcscmp_s(str1, LEN, str2, LEN, &ind);
    ERR(EOK)
    INDCMP(<= 0)
    /* sgn with -m32 or cross on linux */
    RELAXEDCMP()

    /*--------------------------------------------------*/

    wcscpy(str1, L"keep it simple");
    wcscpy(str2, L"keep it simplified");

    rc = wcscmp_s(str1, LEN, str2, LEN, &ind);
    ERR(EOK)
    INDCMP(>= 0)
    /* sgn with -m32 or cross on linux */
    RELAXEDCMP()

    /*--------------------------------------------------*/

    /* the compiler does not know the size: BOS_UNKNOWN path */
    {
        static volatile size_t hsz = LEN * sizeof(wchar_t);
        wchar_t *hd = (wchar_t *)malloc(hsz);

        if (!hd)
            return errs + 1;
        wcscpy(hd, L"abc");
        rc = wcscmp_s(hd, RSIZE_MAX_STR + 1, str2, LEN, &ind);
        ERR(ESLEMAX)
        INDZERO()
        free(hd);
    }

    /* full, unterminated buffers: no read of dest[dmax] or src[smax] */
    {
        wchar_t *h1 = (wchar_t *)malloc(4 * sizeof(wchar_t));
        wchar_t *h2 = (wchar_t *)malloc(4 * sizeof(wchar_t));

        wmemcpy(h1, L"abcd", 4);
        wmemcpy(h2, L"abcd", 4);
        ind = 1;
        rc = wcscmp_s(h1, 4, h2, 4, &ind);
        ERR(EOK)
        INDZERO()
        free(h1);
        free(h2);
    }

#if SIZEOF_WCHAR_T >= 4
    /* the difference does not fit into an int */
    str1[0] = (wchar_t)0x7fffffff;
    str1[1] = 0;
    str2[0] = (wchar_t)0x80000000;
    str2[1] = 0;
    rc = wcscmp_s(str1, LEN, str2, LEN, &ind);
    ERR(EOK)
    if (ind == 0 || (str1[0] > str2[0]) != (ind > 0)) {
        debug_printf("%s %u  Error ind=%d\n", __FUNCTION__, __LINE__, ind);
        errs++;
    }
#endif

    return (errs);
}

int main(void) { return (test_wcscmp_s()); }
