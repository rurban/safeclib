/*------------------------------------------------------------------
 * test_wcsicmp_s
 * File 'wcsicmp_s.c'
 * Lines executed:76.19% of 42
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
int test_wcsicmp_s(void);

int test_wcsicmp_s(void) {
    errno_t rc;
    int ind;
    int std_ind;
    int errs = 0;

    /*--------------------------------------------------*/

#ifndef HAVE_CT_BOS_OVR
    EXPECT_BOS("empty dest")
    rc = wcsicmp_s(NULL, LEN, str2, LEN, &ind);
    ERR(ESNULLP)
    INDZERO()

    EXPECT_BOS("empty src")
    rc = wcsicmp_s(str1, LEN, NULL, LEN, &ind);
    ERR(ESNULLP)
    INDZERO()

    EXPECT_BOS("empty resultp")
    rc = wcsicmp_s(str1, LEN, str2, LEN, NULL);
    ERR(ESNULLP)

    EXPECT_BOS("empty dest or dmax")
    rc = wcsicmp_s(str1, 0, str2, LEN, &ind);
    ERR(ESZEROL)
    INDZERO()

    EXPECT_BOS("empty src or smax")
    rc = wcsicmp_s(str1, LEN, str2, 0, &ind);
    ERR(ESZEROL)
    INDZERO()

    EXPECT_BOS("dest overflow")
    rc = wcsicmp_s(str1, RSIZE_MAX_STR + 1, str2, LEN, &ind);
    ERR(ESLEMAX)
    INDZERO()

    EXPECT_BOS("src overflow")
    rc = wcsicmp_s(str1, LEN, str2, RSIZE_MAX_STR + 1, &ind);
    ERR(ESLEMAX)
    INDZERO()

#ifdef HAVE___BUILTIN_OBJECT_SIZE
    EXPECT_BOS("dest overflow")
    rc = wcsicmp_s(str1, LEN + 1, str2, LEN, &ind);
    ERR(EOVERFLOW);
    INDZERO()

    EXPECT_BOS("src overflow")
    rc = wcsicmp_s(str1, LEN, str2, LEN + 1, &ind);
    ERR(EOVERFLOW)
    INDZERO()
#endif

#endif

    /*--------------------------------------------------*/

    str1[0] = L'\0';
    str2[0] = L'\0';

    rc = wcsicmp_s(str1, LEN, str2, LEN, &ind);
    ERR(EOK)
    INDZERO()

    STDCMP()

    /*--------------------------------------------------*/

    wcscpy(str1, L"Keep it simple");
    wcscpy(str2, L"keep it simple");

    rc = wcsicmp_s(str1, 15, str2, LEN, &ind);
    ERR(EOK)
    INDZERO()

    /*--------------------------------------------------*/

    /* fold-case both */
    wcscpy(str1, L"Simple A"
                 L"\x100");
    wcscpy(str2, L"simple a"
                 L"\x61"
                 L"\x304");

    rc = wcsicmp_s(str1, LEN, str2, LEN, &ind);
    ERR(EOK)
    INDZERO()

    /*--------------------------------------------------*/

    /*   p - x ==  -8  */
    wcscpy(str1, L"keep it simple");
    wcscpy(str2, L"keex it simple");

    rc = wcsicmp_s(str1, LEN, str2, LEN, &ind);
    ERR(EOK)
    INDCMP(!= -8)
    /* sgn with -m32 or cross on linux */
    RELAXEDCMP()

    /*--------------------------------------------------*/

    wcscpy(str1, L"keep it simple");

    rc = wcsicmp_s(str1, LEN, str1, LEN, &ind);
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

    rc = wcsicmp_s(str1, LEN, str2, LEN, &ind);
    ERR(EOK)
    INDCMP(<= 0)
    /* sgn with -m32 or cross on linux */
    RELAXEDCMP()

    /*--------------------------------------------------*/

    wcscpy(str1, L"keep it simple");
    wcscpy(str2, L"keep it simplified");

    rc = wcsicmp_s(str1, LEN, str2, LEN, &ind);
    ERR(EOK)
    INDCMP(>= 0)
    /* sgn with -m32 or cross on linux */
    RELAXEDCMP()

    /*--------------------------------------------------*/

    /* the compiler does not know the sizes: BOS_UNKNOWN paths */
    {
        static volatile size_t hsz = LEN * sizeof(wchar_t);
        wchar_t *hd = (wchar_t *)malloc(hsz);

        if (!hd)
            return errs + 1;
        wcscpy(hd, L"abc");
        rc = wcsicmp_s(hd, RSIZE_MAX_STR + 1, str2, LEN, &ind);
        ERR(ESLEMAX)
        INDZERO()

        wcscpy(str2, L"ABC");
        rc = wcsicmp_s(hd, LEN, str2, LEN, &ind);
        ERR(EOK)
        INDZERO()
        free(hd);
    }

    /* multi-char folds fit into the fold buffer */
    wcscpy(str1, L"\x1f82\x1f82");
    wcscpy(str2, L"a");
    rc = wcsicmp_s(str1, 2, str2, LEN, &ind);
    ERR(EOK)
    INDCMP(<= 0)

    rc = wcsicmp_s(str2, LEN, str1, 2, &ind);
    ERR(EOK)
    INDCMP(>= 0)

    /* wcsfc_s needs spare room: smax equals the string length */
    wcscpy(str1, L"abc");
    wcscpy(str2, L"ABC");
    rc = wcsicmp_s(str1, 3, str2, 3, &ind);
    ERR(EOK)
    INDZERO()

    /* full, unterminated buffers: no read of dest[dmax] or src[smax] */
    {
        wchar_t *h1 = (wchar_t *)malloc(4 * sizeof(wchar_t));
        wchar_t *h2 = (wchar_t *)malloc(4 * sizeof(wchar_t));

        wmemcpy(h1, L"ABCD", 4);
        wmemcpy(h2, L"abcd", 4);
        ind = 1;
        rc = wcsicmp_s(h1, 4, h2, 4, &ind);
        ERR(EOK)
        INDZERO()

        h2[3] = L'e';
        rc = wcsicmp_s(h1, 4, h2, 4, &ind);
        ERR(EOK)
        INDCMP(>= 0)
        free(h1);
        free(h2);
    }

    return (errs);
}

int main(void) { return (test_wcsicmp_s()); }
