/*------------------------------------------------------------------
 * test_u8towcs_s
 * File 'extu8/u8towcs_s.c'
 * Lines executed:100.00% of 39
 *------------------------------------------------------------------
 */

#include "test_private.h"
#include "safe_u8_lib.h"
#define HAVE_NATIVE 0
#include "test_msvcrt.h"

#define LEN (128)

#ifdef HAVE_WCHAR_H
int test_u8towcs_s(void);

int test_u8towcs_s(void) {
    errno_t rc;
    int errs = 0;
    size_t n;
    wchar_t wdest[LEN];

    /*--------------------------------------------------*/
    /* ASCII-only */

    n = 0;
    rc = u8towcs_s(&n, wdest, LEN, (const char8_t *)"hello", LEN);
    ERR(EOK)
    if (n != 5) {
        debug_printf("%s %u  n=%zu, expected 5\n", __FUNCTION__, __LINE__, n);
        errs++;
    }
    WEXPSTR(wdest, L"hello")

    /*--------------------------------------------------*/
    /* multi-byte codepoints: e-acute (2 bytes), check mark (3 bytes) */

    n = 0;
    rc =
        u8towcs_s(&n, wdest, LEN, (const char8_t *)"\xC3\xA9\xE2\x9C\x93", LEN);
    ERR(EOK)
    if (n != 2) {
        debug_printf("%s %u  n=%zu, expected 2\n", __FUNCTION__, __LINE__, n);
        errs++;
    }
    if (wdest[0] != 0xE9) {
        debug_printf("%s %u  wdest[0]=U+%04X, expected U+00E9\n", __FUNCTION__,
                     __LINE__, (unsigned)wdest[0]);
        errs++;
    }
    if (wdest[1] != 0x2713) {
        debug_printf("%s %u  wdest[1]=U+%04X, expected U+2713\n", __FUNCTION__,
                     __LINE__, (unsigned)wdest[1]);
        errs++;
    }

    /* len is the room in dest, independent of the size of src */
    {
        char8_t s4[4] = {'a', 'b', 'c', 0};
        n = 0;
        rc = u8towcs_s(&n, wdest, LEN, s4, LEN - 1);
        ERR(EOK)
        WEXPSTR(wdest, L"abc")
    }

    /*--------------------------------------------------*/
    /* illegal UTF-8 (overlong encoding of NUL) */

    n = 0;
    rc = u8towcs_s(&n, wdest, LEN, (const char8_t *)"\xC0\x80", LEN);
    ERR(EILSEQ)

    /*--------------------------------------------------*/
    /* null src */

#ifndef HAVE_CT_BOS_OVR
    EXPECT_BOS("empty src")
    n = 0;
    rc = u8towcs_s(&n, wdest, LEN, NULL, LEN);
    ERR(ESNULLP)
#endif

    /* null src in the count mode, with dest = NULL. And with a dest, which
       is cleared only when dmax is valid */
    {
        wchar_t *volatile vnd = NULL;
        const char8_t *volatile vns = NULL;
        static volatile size_t vz = 0;

        n = 99;
        rc = u8towcs_s(&n, vnd, 8, vns, 8);
        ERR(ESNULLP)
        if (n != 0) {
            debug_printf("%s %u  n=%zu, expected 0\n", __FUNCTION__, __LINE__,
                         n);
            errs++;
        }

        wdest[0] = L'x';
        rc = u8towcs_s(&n, wdest, vz, vns, 8);
        ERR(ESZEROL)
        if (wdest[0] != L'x') {
            debug_printf("%s %u  dest written with dmax 0\n", __FUNCTION__,
                         __LINE__);
            errs++;
        }

        rc = u8towcs_s(&n, wdest, LEN, vns, 8);
        ERR(ESNULLP)
        WEXPNULL(wdest)
    }

    /*--------------------------------------------------*/
    /* dest too small (dmax leaves no room) */

    n = 0;
    rc = u8towcs_s(&n, wdest, 2, (const char8_t *)"abc", LEN);
    ERR(ESNOSPC)

    /*--------------------------------------------------*/

    /*--------------------------------------------------*/
    /* len smaller than the converted string */

    n = 0;
    rc = u8towcs_s(&n, wdest, LEN, (const char8_t *)"abc", 2);
    ERR(ESNOSPC)

    /*--------------------------------------------------*/
    /* dest overlaps src */

    {
        wchar_t ov[8];
        wchar_t *volatile vov = ov;
        n = 0;
        rc = u8towcs_s(&n, ov, 8, (const char8_t *)(void *)vov, LEN);
        ERR(ESOVRLP)
    }

    /*--------------------------------------------------*/
    /* dmax/len > RSIZE_MAX_WSTR. Hide the size from the compiler. */
    {
        static volatile size_t hsz = 8 * sizeof(wchar_t);
        wchar_t *hp = (wchar_t *)malloc(hsz);
        if (!hp)
            return errs + 1;
        n = 0;
        rc = u8towcs_s(&n, hp, RSIZE_MAX_WSTR + 1, (const char8_t *)"abc", 3);
        ERR(ESLEMAX)
        rc = u8towcs_s(&n, hp, 8, (const char8_t *)"abc", RSIZE_MAX_WSTR + 1);
        ERR(ESLEMAX)
        rc = u8towcs_s(&n, hp, 8, (const char8_t *)"abc", 3);
        ERR(EOK)
        if (n != 3 || hp[0] != L'a' || hp[2] != L'c' || hp[3] != L'\0') {
            debug_printf("%s %u  wrong result\n", __FUNCTION__, __LINE__);
            errs++;
        }

        /* with a known size of dest: dmax * sizeof(wchar_t) wraps around
           to exactly this size */
        {
            volatile rsize_t vdmax = RSIZE_MAX / sizeof(wchar_t) + 1 + 8;
            hp[0] = L'x';
            rc = _u8towcs_s_chk(&n, hp, vdmax,
                                (const char8_t *)"0123456789abcdef", 16, hsz);
            ERR(ESLEMAX)
            WEXPNULL(hp)
        }
        free(hp);
    }

    return (errs);
}
#endif

#ifndef __KERNEL__
int main(void) {
#ifdef HAVE_WCHAR_H
    return (test_u8towcs_s());
#else
    return 0;
#endif
}
#endif
