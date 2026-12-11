/*------------------------------------------------------------------
 * test_wcstou8_s
 * File 'extu8/wcstou8_s.c'
 * Lines executed:97.30% of 37
 *------------------------------------------------------------------
 */

#include "test_private.h"
#include "safe_u8_lib.h"

#define LEN (128)

int test_wcstou8_s(void);

int test_wcstou8_s(void) {
    errno_t rc;
    int errs = 0;
    size_t n;
    char8_t dest[LEN];

    /*--------------------------------------------------*/
    /* ASCII-only */

    n = 0;
    rc = wcstou8_s(&n, dest, LEN, L"hello", 6);
    ERR(EOK)
    if (n != 5) {
        debug_printf("%s %u  n=%zu, expected 5\n", __FUNCTION__, __LINE__, n);
        errs++;
    }
    EXPSTR((char *)dest, "hello")

    /*--------------------------------------------------*/
    /* multi-byte codepoints: e-acute (U+00E9), check mark (U+2713) */

    {
        wchar_t wsrc[3] = {0xE9, 0x2713, 0};
        n = 0;
#ifndef HAVE_CT_BOS_OVR
        rc = wcstou8_s(&n, dest, LEN, wsrc, LEN);
        ERR(EOK)
        EXPSTR((char *)dest, "\xC3\xA9\xE2\x9C\x93")
#endif
    }

    /*--------------------------------------------------*/
    /* illegal wide character: encoded surrogate half */

    {
        wchar_t wsrc[2] = {0xD800, 0};
        n = 0;
#ifndef HAVE_CT_BOS_OVR
        rc = wcstou8_s(&n, dest, LEN, wsrc, LEN);
        ERR(EILSEQ)
#endif
    }

    /*--------------------------------------------------*/
    /* null src */

#ifndef HAVE_CT_BOS_OVR
    EXPECT_BOS("empty src")
    n = 0;
    rc = wcstou8_s(&n, dest, LEN, NULL, LEN);
    ERR(ESNULLP)
#endif

    /*--------------------------------------------------*/
    /* dest too small */

#ifndef HAVE_CT_BOS_OVR
    n = 0;
    rc = wcstou8_s(&n, dest, 2, L"abc", LEN);
    ERR(ESNOSPC)
#endif

    /*--------------------------------------------------*/

    /*--------------------------------------------------*/
    /* dest overlaps src */

#ifndef HAVE_CT_BOS_OVR
    n = 0;
    rc = wcstou8_s(&n, dest, LEN, (const wchar_t *)(void *)dest, LEN);
    ERR(ESOVRLP)
#endif

    /*--------------------------------------------------*/
    /* dmax > RSIZE_MAX_STR is only checked for a dest of unknown size.
       Hide the size from the compiler. */
    {
        static volatile size_t hsz = 16;
        char8_t *hp = (char8_t *)malloc(hsz);
        if (!hp)
            return errs + 1;
        n = 0;
        rc = wcstou8_s(&n, hp, RSIZE_MAX_STR + 1, L"abc", 3);
        ERR(ESLEMAX)
        rc = wcstou8_s(&n, hp, 16, L"abc", 3);
        ERR(EOK)
        if (n != 3 || strcmp((char *)hp, "abc") != 0) {
            debug_printf("%s %u  wrong result\n", __FUNCTION__, __LINE__);
            errs++;
        }

        /* the 2 bytes of the 2nd character would exceed len */
        {
            wchar_t wsrc[3] = {L'A', 0xE9, 0};
            strcpy((char *)hp, "zzz");
            n = 99;
            rc = wcstou8_s(&n, hp, 16, wsrc, 2);
            ERR(ESNOSPC)
            EXPNULL((char *)hp)
            if (n != 0) {
                debug_printf("%s %u  n=%zu, expected 0\n", __FUNCTION__,
                             __LINE__, n);
                errs++;
            }
            rc = wcstou8_s(&n, hp, 16, wsrc, 3);
            ERR(EOK)
            EXPSTR((char *)hp, "A\xC3\xA9")
            if (n != 3) {
                debug_printf("%s %u  n=%zu, expected 3\n", __FUNCTION__,
                             __LINE__, n);
                errs++;
            }
        }
        free(hp);
    }

    return (errs);
}

int main(void) { return (test_wcstou8_s()); }
