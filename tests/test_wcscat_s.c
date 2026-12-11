/*------------------------------------------------------------------
 * test_wcscat_s
 * File 'wchar/wcscat_s.c'
 * Lines executed:100.00% of 62
 *
 *------------------------------------------------------------------
 */

#include "test_private.h"
#include "safe_str_lib.h"

#ifdef HAVE_WCSCAT_S
#define HAVE_NATIVE 1
#else
#define HAVE_NATIVE 0
#endif
#include "test_msvcrt.h"

#define LEN (128)

static wchar_t str1[LEN];
static wchar_t str2[LEN];
int test_wcscat_s(void);

int test_wcscat_s(void) {
    errno_t rc;
    int32_t len1;
    int32_t len2;
    int32_t len3;
    int errs = 0;

    /*--------------------------------------------------*/

    print_msvcrt(use_msvcrt);
#ifndef HAVE_CT_BOS_OVR
    EXPECT_BOS("empty dest")
    rc = wcscat_s(NULL, LEN, str2);
    init_msvcrt(rc == ESNULLP, &use_msvcrt);
    ERR_MSVC(ESNULLP, EINVAL);

    EXPECT_BOS("empty src")
    rc = wcscat_s(str1, LEN, NULL);
    ERR_MSVC(ESNULLP, EINVAL);

    wcscpy(str1, L"untouched");
    EXPECT_BOS("empty dest or dmax")
    rc = wcscat_s(str1, 0, str2);
    ERR_MSVC(ESZEROL, EINVAL);
    WEXPSTR(str1, L"untouched");

    EXPECT_BOS("dest overflow")
    rc = wcscat_s(str1, (RSIZE_MAX_STR + 1), str2);
    ERR_MSVC(ESLEMAX, 0);
    WEXPSTR(str1, L"untouched");

#ifdef HAVE___BUILTIN_OBJECT_SIZE
    wcscpy(str1, L"untouched");
    EXPECT_BOS("dest overflow")
    rc = wcscat_s(str1, LEN + 1, str2);
    ERR_MSVC(EOVERFLOW, 0);
    WEXPSTR(str1, L"untouched");
#endif

#endif

    /*--------------------------------------------------*/

    wcscpy(str1, L"aaaaaaaaaa");
    wcscpy(str2, L"keep it simple");

    rc = wcscat_s(str1, 1, str2);
    ERR_MSVC(ESUNTERM, EINVAL);
    WEXPNULL(str1)

    /*--------------------------------------------------*/

    wcscpy(str1, L"aaaaaaaaaa");
    wcscpy(str2, L"keep it simple");

    rc = wcscat_s(str1, 2, str2);
    ERR_MSVC(ESUNTERM, EINVAL);
    WEXPNULL(str1)

    /*--------------------------------------------------*/

    wcscpy(&str1[0], L"aaaaaaaaaa");
    wcscpy(&str2[0], L"keep it simple");

    len1 = wcslen(str1);
    len2 = wcslen(str2);

    rc = wcscat_s(str1, 50, str2);
    ERR(EOK)
    len3 = wcslen(str1);
    if (len3 != (len1 + len2)) {
        debug_printf("%s %u lengths wrong: %u  %u  %u \n", __FUNCTION__,
                     __LINE__, len1, len2, len3);
        errs++;
    }

    /*--------------------------------------------------*/

    str1[0] = L'\0';
    wcscpy(str2, L"keep it simple");

    rc = wcscat_s(str1, 1, str2);
    ERR_MSVC(ESNOSPC, ERANGE);
    WEXPNULL(str1)

    /*--------------------------------------------------*/

    str1[0] = L'\0';
    wcscpy(str2, L"keep it simple");

    rc = wcscat_s(str1, 2, str2);
    ERR_MSVC(ESNOSPC, ERANGE);
    WEXPNULL(str1)

    /*--------------------------------------------------*/

    wcscpy(str1, L"aaaaaaaaaa");
    wcscpy(str2, L"keep it simple");

    rc = wcscat_s(str1, 1, str2);
    ERR_MSVC(ESUNTERM, EINVAL);
    WCHECK_SLACK(str1, 1);

    /*--------------------------------------------------*/

    wcscpy(str1, L"aaaaaaaaaa");
    wcscpy(str2, L"keep it simple");

    rc = wcscat_s(str1, 2, str2);
    ERR_MSVC(ESUNTERM, EINVAL);
    WCHECK_SLACK(str1, 2);

    /*--------------------------------------------------*/

    wcscpy(str1, L"abcd");

    rc = wcscat_s(&str1[0], 8, &str1[3]);
    ERR_MSVC(ESOVRLP, EINVAL);
    WEXPNULL(str1)
    WCHECK_SLACK(str1, 8);

    wcscpy(str1, L"abcd");

    rc = wcscat_s(&str1[0], 4, &str1[3]);
    ERR_MSVC(ESOVRLP, EINVAL);
    WEXPNULL(str1)
    WCHECK_SLACK(str1, 4);

    /*--------------------------------------------------*/

    wcscpy(str1, L"abcdefgh");

    rc = wcscat_s(&str1[3], 5, &str1[0]);
    ERR_MSVC(ESUNTERM, EINVAL);
    WEXPNULL(&str1[3])
    WCHECK_SLACK(&str1[3], 5);

    /*--------------------------------------------------*/

    wcscpy(str1, L"abcdefgh");

    rc = wcscat_s(&str1[3], 12, &str1[0]);
    ERR_MSVC(ESOVRLP, EOK);
    WEXPNULL(&str1[3])
    WCHECK_SLACK(&str1[3], 12);

    /*--------------------------------------------------*/

    str1[0] = L'\0';
    wcscpy(str2, L"keep it simple");
    len2 = wcslen(str2);

    rc = wcscat_s(str1, 20, str2);
    ERR(EOK)
    WEXPSTR(str1, str2)
    WCHECK_SLACK(&str1[len2], 20 - len2);

    /*--------------------------------------------------*/

    str1[0] = L'\0';
    str2[0] = L'\0';

    rc = wcscat_s(str1, LEN, str2);
    ERR(EOK)
    WEXPNULL(str1)
    WCHECK_SLACK(str1, LEN);

    /*--------------------------------------------------*/

    str1[0] = L'\0';
    wcscpy(str2, L"keep it simple");

    rc = wcscat_s(str1, LEN, str2);
    ERR(EOK)
    WEXPSTR(str1, str2)
    WCHECK_SLACK(&str1[len2], LEN - len2);

    /*--------------------------------------------------*/

    wcscpy(str1, L"qqweqq");
    wcscpy(str2, L"keep it simple");

    rc = wcscat_s(str1, LEN, str2);
    ERR(EOK)
    WEXPSTR(str1, L"qqweqqkeep it simple")
    len1 = wcslen(str1);
    WCHECK_SLACK(&str1[len1], LEN - len1);

    /*--------------------------------------------------*/

    wcscpy(str1, L"1234");
    wcscpy(str2, L"keep it simple");

    rc = wcscat_s(str1, 12, str2);
    ERR_MSVC(ESNOSPC, ERANGE);
    WEXPNULL(str1)
    WCHECK_SLACK(str1, 12);

    /*--------------------------------------------------*/

    wcscpy(str1, L"1234");
    wcscpy(str2, L"keep it simple");

    rc = wcscat_s(str1, 52, str2);
    ERR(EOK)
    WEXPSTR(str1, L"1234keep it simple")
    len1 = wcslen(str1);
    WCHECK_SLACK(&str1[len1], 52 - len1);

    /*--------------------------------------------------*/

    wcscpy(str1, L"12345678901234567890");

    rc = wcscat_s(str1, 8, &str1[7]);
    ERR_MSVC(ESOVRLP, EINVAL);
    WEXPNULL(str1)
    WCHECK_SLACK(str1, 8);

    /*--------------------------------------------------*/

    wcscpy(str1, L"123456789");

    rc = wcscat_s(str1, 9, &str1[8]);
    ERR_MSVC(ESOVRLP, EINVAL);
    WEXPNULL(str1)
    WCHECK_SLACK(str1, 9);

    /*--------------------------------------------------*/

    wcscpy(str2, L"123");
    wcscpy(str1, L"keep it simple");

    rc = wcscat_s(str2, 31, &str1[0]);
    ERR(EOK)
    WEXPSTR(str2, L"123keep it simple")
    len2 = wcslen(str2);
    WCHECK_SLACK(&str2[len2], 31 - len2);

    /*--------------------------------------------------*/

    wcscpy(str2, L"1234");
    wcscpy(str1, L"56789");

    rc = wcscat_s(str2, 10, str1);
    ERR(EOK)
    WEXPSTR(str2, L"123456789")
    len2 = wcslen(str2);
    WCHECK_SLACK(&str2[len2], 10 - len2);

    /*--------------------------------------------------*/

    /*--------------------------------------------------*/
    /* overlap found while appending: src is behind the dest terminator */

    wcscpy(str1, L"abcdefghij");
    str1[2] = L'\0';

    rc = wcscat_s(&str1[0], 8, &str1[5]);
    ERR_MSVC(ESOVRLP, EINVAL);
    WEXPNULL(str1)
    WCHECK_SLACK(str1, 8);

    /*--------------------------------------------------*/
    /* dmax exceeds max, hidden dest size */
    if (!use_msvcrt) {
        static volatile size_t hsz = 16;
        static volatile size_t hbig = RSIZE_MAX_WSTR + 1;
        wchar_t *hp = (wchar_t *)malloc(hsz * sizeof(wchar_t));

        if (!hp) {
            return errs + 1;
        }
        wcscpy(hp, L"abc");
        wcscpy(str2, L"def");
        rc = wcscat_s(hp, hbig, str2);
        ERR(ESLEMAX);
        WEXPSTR(hp, L"abc");

        /* known dest size: dmax * sizeof(wchar_t) wraps around */
        wcscpy(str1, L"abc");
        hbig = (size_t)-1 / sizeof(wchar_t) + 1 + LEN;
        rc = wcscat_s(str1, hbig, str2);
        ERR(ESLEMAX);
        WEXPSTR(str1, L"abc");
        free(hp);
    }

    /*--------------------------------------------------*/
    /* src below dest, long tail is slack-cleared */

    wmemset(str1, L'x', LEN - 1);
    str1[LEN - 1] = L'\0';
    wcscpy(str1, L"ab");
    wcscpy(&str1[40], L"cd");
    memset(&str1[43], 'y', 40 * sizeof(wchar_t));

    rc = wcscat_s(&str1[40], 80, &str1[0]);
    ERR(EOK);
    WEXPSTR(&str1[40], L"cdab");
    WCHECK_SLACK(&str1[44], 76);

    return (errs);
}

int main(void) { return (test_wcscat_s()); }
