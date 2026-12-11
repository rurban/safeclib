/*------------------------------------------------------------------
 * test_u8rtowcs_s
 * File 'extu8/u8rtowcs_s.c'
 * Lines executed:100.00% of 42
 *------------------------------------------------------------------
 */

#include "test_private.h"
#include "safe_u8_lib.h"
#include "safe_mem_lib.h"

#define LEN (128)

static volatile size_t vlen = LEN;
static volatile size_t vrmw = RSIZE_MAX_WSTR + 1;

int test_u8rtowcs_s(void);

int test_u8rtowcs_s(void) {
    errno_t rc;
    int errs = 0;
    size_t n;
    mbstate_t ps;
    wchar_t wdest[LEN];

    /*--------------------------------------------------*/
    /* one-shot conversion */

    rc = memset_s(&ps, sizeof(ps), 0, sizeof(ps));
    ERR(EOK) {
        const char8_t *p = (const char8_t *)"hi\xC3\xA9";
        n = 0;
        rc = u8rtowcs_s(&n, wdest, LEN, &p, LEN, &ps);
        ERR(EOK)
        if (n != 3) {
            debug_printf("%s %u  n=%zu, expected 3\n", __FUNCTION__, __LINE__,
                         n);
            errs++;
        }
        WEXPSTR(wdest, L"hi\x00E9")
        EXPNULL(p)
    }

    /*--------------------------------------------------*/
    /* restartable: convert in two chunks of 2 chars each */

    rc = memset_s(&ps, sizeof(ps), 0, sizeof(ps));
    ERR(EOK) {
        const char8_t *p = (const char8_t *)"abcdef";
        wchar_t chunk[3];

        n = 0;
        rc = u8rtowcs_s(&n, chunk, 3, &p, 2, &ps);
        ERR(EOK)
        if (n != 2 || chunk[0] != L'a' || chunk[1] != L'b') {
            debug_printf("%s %u  chunk1 wrong\n", __FUNCTION__, __LINE__);
            errs++;
        }

        n = 0;
        rc = u8rtowcs_s(&n, chunk, 3, &p, 2, &ps);
        ERR(EOK)
        if (n != 2 || chunk[0] != L'c' || chunk[1] != L'd') {
            debug_printf("%s %u  chunk2 wrong\n", __FUNCTION__, __LINE__);
            errs++;
        }

        n = 0;
        rc = u8rtowcs_s(&n, chunk, 3, &p, 2, &ps);
        ERR(EOK)
        if (n != 2 || chunk[0] != L'e' || chunk[1] != L'f') {
            debug_printf("%s %u  chunk3 wrong\n", __FUNCTION__, __LINE__);
            errs++;
        }
        EXPNULL(p)
    }

    /*--------------------------------------------------*/
    /* illegal UTF-8 */

    rc = memset_s(&ps, sizeof(ps), 0, sizeof(ps));
    ERR(EOK) {
        const char8_t *p = (const char8_t *)"\xC0\x80";
        n = 0;
        rc = u8rtowcs_s(&n, wdest, LEN, &p, LEN, &ps);
        ERR(EILSEQ)
    }

    /*--------------------------------------------------*/
    /* null ps */

#ifndef HAVE_CT_BOS_OVR
    EXPECT_BOS("empty ps") {
        const char8_t *p = (const char8_t *)"hi";
        n = 0;
        rc = u8rtowcs_s(&n, wdest, LEN, &p, LEN, NULL);
        ERR(ESNULLP)
    }
#endif

    /* null *srcp in the count mode, with dest = NULL. And with a dest, which
       is cleared only when dmax is valid */
    rc = memset_s(&ps, sizeof(ps), 0, sizeof(ps));
    ERR(EOK) {
        wchar_t *volatile vnd = NULL;
        const char8_t *volatile vns = NULL;
        static volatile size_t vz = 0;
        const char8_t *p = vns;

        n = 99;
        rc = u8rtowcs_s(&n, vnd, 8, &p, 8, &ps);
        ERR(ESNULLP)
        if (n != 0) {
            debug_printf("%s %u  n=%zu, expected 0\n", __FUNCTION__, __LINE__,
                         n);
            errs++;
        }

        wdest[0] = L'x';
        rc = u8rtowcs_s(&n, wdest, vz, &p, vz, &ps);
        ERR(ESZEROL)
        if (wdest[0] != L'x') {
            debug_printf("%s %u  dest written with dmax 0\n", __FUNCTION__,
                         __LINE__);
            errs++;
        }

        rc = u8rtowcs_s(&n, wdest, LEN, &p, 8, &ps);
        ERR(ESNULLP)
        WEXPNULL(wdest)
    }

    /*--------------------------------------------------*/

    /*--------------------------------------------------*/
    /* no room in dest: nothing consumed */

    rc = memset_s(&ps, sizeof(ps), 0, sizeof(ps));
    ERR(EOK) {
        const char8_t *p = (const char8_t *)"abc";
        const char8_t *p0 = p;
        wchar_t one[1];

        n = 99;
        rc = u8rtowcs_s(&n, one, 1, &p, vlen, &ps);
        ERR(EOK)
        if (n != 0 || p != p0 || one[0] != L'\0') {
            debug_printf("%s %u  n=%zu, p advanced\n", __FUNCTION__, __LINE__,
                         n);
            errs++;
        }
    }

    /*--------------------------------------------------*/
    /* dest overlaps src */

    rc = memset_s(&ps, sizeof(ps), 0, sizeof(ps));
    ERR(EOK) {
        wchar_t ov[8];
        const char8_t *p = (const char8_t *)(void *)ov;
        n = 0;
        rc = u8rtowcs_s(&n, ov, 8, &p, vlen, &ps);
        ERR(ESOVRLP)
    }

    /*--------------------------------------------------*/
    /* dmax/len > RSIZE_MAX_WSTR. Hide the size from the compiler. */
    {
        static volatile size_t hsz = 8 * sizeof(wchar_t);
        wchar_t *hp = (wchar_t *)malloc(hsz);
        const char8_t *p = (const char8_t *)"abc";
        if (!hp)
            return errs + 1;
        rc = memset_s(&ps, sizeof(ps), 0, sizeof(ps));
        ERR(EOK)
        n = 0;
        rc = u8rtowcs_s(&n, hp, RSIZE_MAX_WSTR + 1, &p, 3, &ps);
        ERR(ESLEMAX)
        rc = u8rtowcs_s(&n, hp, 8, &p, vrmw, &ps);
        ERR(ESLEMAX)
        rc = u8rtowcs_s(&n, hp, 8, &p, 3, &ps);
        ERR(EOK)
        if (n != 3 || hp[0] != L'a' || hp[2] != L'c' || hp[3] != L'\0') {
            debug_printf("%s %u  wrong result\n", __FUNCTION__, __LINE__);
            errs++;
        }

        /* with a known size of dest: dmax * sizeof(wchar_t) wraps around
           to exactly this size */
        {
            volatile rsize_t vdmax = RSIZE_MAX / sizeof(wchar_t) + 1 + 8;
            p = (const char8_t *)"0123456789abcdef";
            hp[0] = L'x';
            rc = _u8rtowcs_s_chk(&n, hp, vdmax, &p, 16, &ps, hsz);
            ERR(ESLEMAX)
            WEXPNULL(hp)
        }
        free(hp);
    }

    return (errs);
}

int main(void) { return (test_u8rtowcs_s()); }
