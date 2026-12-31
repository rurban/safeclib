/*------------------------------------------------------------------
 * test_wcsnset_s
 * File 'wcsnset_s.c'
 * Lines executed:100.00% of 23
 *
 *------------------------------------------------------------------
 */

#include "test_private.h"
#include <stdlib.h>
#include "safe_str_lib.h"

#define LEN (128)

static volatile wchar_t vbadwc = (wchar_t)0x110000;

int main(void) {
    errno_t rc;
    rsize_t max_len;
    wchar_t str1[LEN];
    wchar_t value = L'\0';
    uint32_t j;
    int errs = 0;

    /*--------------------------------------------------*/

#ifndef HAVE_CT_BOS_OVR
    EXPECT_BOS("empty dest")
    rc = wcsnset_s(NULL, 5, value, 5);
    ERR(ESNULLP)

    EXPECT_BOS("empty dest or dmax")
    rc = wcsnset_s(str1, 0, 0, 5);
    ERR(ESZEROL)

#if SIZEOF_WCHAR_T > 2
    EXPECT_BOS("value overflow >0x10ffff")
    rc = wcsset_s(str1, LEN, 0x110000);
    ERR(ESLEMAX);
#endif

    EXPECT_BOS("dest overflow")
    rc = wcsnset_s(str1, RSIZE_MAX_WSTR + 1, 0, 5);
    ERR(ESLEMAX);

#ifdef HAVE___BUILTIN_OBJECT_SIZE
    EXPECT_BOS("dest overflow")
    rc = wcsnset_s(str1, LEN + 1, 0, 5);
    ERR(EOVERFLOW);
    WCHECK_SLACK(str1, LEN);
#endif
#endif

    rc = wcsnset_s(str1, LEN - 1, L' ', LEN);
    ERR(ESNOSPC);
    WCHECK_SLACK(str1, LEN - 1);

    /*--------------------------------------------------*/

    wcscpy(str1, L"abc");
    value = L' ';
    max_len = 1;
    rc = wcsnset_s(str1, LEN, value, max_len);
    ERR(EOK)
    for (j = 0; j < max_len; j++) {
        if (str1[j] != value) {
            debug_printf("%s %u   Error rc=%u \n", __FUNCTION__, __LINE__, rc);
            errs++;
        }
    }

    /*--------------------------------------------------*/

    wcscpy(str1, L"abc");
    value = 0;
    max_len = 2;
    rc = wcsnset_s(str1, LEN, value, max_len);
    ERR(EOK)
    for (j = 0; j < max_len; j++) {
        if (str1[j] != value) {
            debug_printf("%s %u   Error rc=%u \n", __FUNCTION__, __LINE__, rc);
            errs++;
        }
    }

    /*--------------------------------------------------*/

    wcscpy(str1, L"abc");
    max_len = 3;
    rc = wcsnset_s(str1, LEN, value, max_len);
    ERR(EOK)
    for (j = 0; j < max_len; j++) {
        if (str1[j] != value) {
            debug_printf("%s %u   Error rc=%u \n", __FUNCTION__, __LINE__, rc);
            errs++;
        }
    }
    WCHECK_SLACK(&str1[3], LEN - 3);

    /*--------------------------------------------------*/

    wcscpy(str1, L"abc");
    max_len = LEN;
    rc = wcsnset_s(str1, LEN, value, max_len);
    ERR(EOK)
    for (j = 0; j < 3; j++) {
        if (str1[j] != value) {
            debug_printf("%s %u   Error rc=%u \n", __FUNCTION__, __LINE__, rc);
            errs++;
        }
    }
    WCHECK_SLACK(&str1[3], LEN - 3);

    /*--------------------------------------------------*/

    wcscpy(str1, L"Now is the time for all data to be zeroed");
    max_len = wcslen(L"Now is the ");

    rc = wcsnset_s(str1, LEN, 0, max_len);
    ERR(EOK)
    if (wcscmp(&str1[max_len], L"time for all data to be zeroed")) {
        debug_printf("%s %u ERROR  --%ls-- \n", __FUNCTION__, __LINE__,
                     &str1[max_len]);
        errs++;
    }

    /*--------------------------------------------------*/

#if SIZEOF_WCHAR_T > 2
    wcscpy(str1, L"abc");
    rc = wcsnset_s(str1, LEN, vbadwc, 2);
    ERR(ESLEMAX)
    WEXPSTR(str1, L"abc")
#endif

    /* the compiler does not know the size: BOS_UNKNOWN path */
    {
        static volatile size_t hsz = LEN * sizeof(wchar_t);
        wchar_t *hd = (wchar_t *)malloc(hsz);

        if (!hd)
            return errs + 1;
        wcscpy(hd, L"abcdef");
        rc = wcsnset_s(hd, RSIZE_MAX_WSTR + 1, L'x', 2);
        ERR(ESLEMAX)
        WEXPSTR(hd, L"abcdef")

        rc = wcsnset_s(hd, LEN, L'x', 2);
        ERR(EOK)
        WEXPSTR(hd, L"xxcdef")
        wmemset(hd, L'a', LEN);
        rc = wcsnset_s(hd, LEN, L'z', LEN);
        ERR(EOK)
        for (j = 0; j < LEN; j++) {
            if (hd[j] != L'z') {
                debug_printf("%s %u   Error rc=%u \n", __FUNCTION__, __LINE__,
                             rc);
                errs++;
            }
        }
        free(hd);
    }
    {
        wchar_t exact[8];
        wmemset(exact, L'a', 8);
        rc = wcsnset_s(exact, 8, L'z', 8);
        ERR(EOK)
        for (j = 0; j < 8; j++) {
            if (exact[j] != L'z') {
                debug_printf("%s %u   Error rc=%u \n", __FUNCTION__, __LINE__,
                             rc);
                errs++;
            }
        }
    }

    return (errs);
}
