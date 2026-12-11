/*------------------------------------------------------------------
 * test_wmemmove_s
 * File 'wchar/wmemmove_s.c'
 * Lines executed:100.00% of 19
 *
 *------------------------------------------------------------------
 */

#include "test_private.h"
#include "test_expmem.h"

#ifdef HAVE_WMEMMOVE_S
#define HAVE_NATIVE 1
#else
#define HAVE_NATIVE 0
#endif
#include "test_msvcrt.h"

#define LEN (1024)

int main(void) {
    errno_t rc;
    uint32_t i;
    rsize_t len;

    wchar_t mem1[LEN];
    wchar_t mem2[LEN];
    int errs = 0;

    /*--------------------------------------------------*/
    print_msvcrt(use_msvcrt);

#ifndef HAVE_CT_BOS_OVR
    for (i = 0; i < LEN; i++) {
        mem1[i] = 33;
    }
    EXPECT_BOS("dest overflow or empty")
    rc = wmemmove_s(NULL, LEN, mem2, LEN);
    init_msvcrt(rc == ESNULLP, &use_msvcrt);
    ERR_MSVC(ESNULLP, EINVAL); /* and untouched */
    EXPMEM(mem1, 0, LEN, 33, sizeof(wchar_t));
    /*--------------------------------------------------*/

    for (i = 0; i < LEN; i++) {
        mem1[i] = 33;
    }
    EXPECT_BOS("dest overflow or empty")
    rc = wmemmove_s(mem1, 0, mem2, LEN);
    ERR_MSVC(ESZEROL, ERANGE); /* and untouched */
    EXPMEM(mem1, 0, LEN, 33, sizeof(wchar_t));
    /*--------------------------------------------------*/

    for (i = 0; i < LEN; i++) {
        mem1[i] = 33;
    }
    for (i = 0; i < LEN; i++) {
        mem2[i] = 44;
    }
    EXPECT_BOS("dest overflow or empty")
    rc = wmemmove_s(mem1, RSIZE_MAX_WMEM + 1, mem2, LEN);
    ERR_MSVC(ESLEMAX, 0); /* and untouched */
    if (!use_msvcrt)
        EXPMEM(mem1, 0, LEN, 33, sizeof(wchar_t));

    /*--------------------------------------------------*/

    for (i = 0; i < LEN; i++) {
        mem1[i] = 33;
    }
    EXPECT_BOS("src overflow or empty")
    rc = wmemmove_s(mem1, LEN, NULL, LEN);
    ERR_MSVC(ESNULLP, EINVAL); /* and cleared */
    EXPMEM(mem1, 0, LEN, 0, sizeof(wchar_t));
#endif
    /*--------------------------------------------------*/

    for (i = 0; i < LEN; i++) {
        mem1[i] = 33;
    }
    rc = wmemmove_s(mem1, 10, mem2, 0);
    ERR(EOK); /* and untouched */
    EXPMEM(mem1, 0, 10, 33, sizeof(wchar_t));
    /*--------------------------------------------------*/

#ifndef HAVE_CT_BOS_OVR
    for (i = 0; i < LEN; i++) {
        mem1[i] = 33;
    }
    EXPECT_BOS("src overflow or empty")
    rc = wmemmove_s(mem1, LEN, mem2, RSIZE_MAX_WMEM + 1);
    ERR_MSVC(ESLEMAX, ERANGE); /* and cleared */
    EXPMEM(mem1, 0, LEN, 0, sizeof(wchar_t));
#endif
    /*--------------------------------------------------*/

    for (i = 0; i < LEN; i++) {
        mem1[i] = 33;
    }
    for (i = 0; i < LEN; i++) {
        mem2[i] = 44;
    }

    /* a valid move */
    len = LEN;
    rc = wmemmove_s(mem1, len, mem2, len);
    ERR(EOK); /* and copied */
    EXPMEM(mem1, 0, len, 44, sizeof(wchar_t));

    /*--------------------------------------------------*/

    for (i = 0; i < LEN; i++) {
        mem1[i] = 33;
    }
    for (i = 0; i < LEN; i++) {
        mem2[i] = 44;
    }

    /* length error */
    len = LEN / sizeof(wchar_t);
    rc = wmemmove_s(mem1, len, mem2, LEN);
    ERR_MSVC(ESNOSPC, ERANGE); /* and cleared */
    EXPMEM(mem1, 0, len, 0, sizeof(wchar_t));

    /*--------------------------------------------------*/

    for (i = 0; i < LEN; i++) {
        mem1[i] = 33;
    }
    for (i = 0; i < LEN; i++) {
        mem2[i] = 44;
    }

    /* invalid length - zero dest */
    len = LEN;
    rc = wmemmove_s(mem1, len, mem2, 0);
    ERR(EOK); /* and untouched */
    EXPMEM(mem1, 0, len, 33, sizeof(wchar_t));

    /*--------------------------------------------------*/

    for (i = 0; i < LEN; i++) {
        mem1[i] = 33;
    }
    for (i = 0; i < LEN; i++) {
        mem2[i] = 44;
    }

    /* invalid length - zero dest */
#ifndef HAVE_CT_BOS_OVR
    len = LEN;
    EXPECT_BOS("src overflow or empty")
    rc = wmemmove_s(mem1, len, mem2, RSIZE_MAX_MEM + 1);
    ERR_MSVC(ESLEMAX, ERANGE); /* and cleared */
    EXPMEM(mem1, 0, len, 0, sizeof(wchar_t));
#endif

    /*--------------------------------------------------*/

    for (i = 0; i < LEN; i++) {
        mem1[i] = 55;
    }
    for (i = 0; i < LEN; i++) {
        mem2[i] = 65;
    }

    /* same ptr - no move */
    rc = wmemmove_s(mem1, LEN, mem1, LEN);
    ERR(EOK); /* and untouched */
    EXPMEM(mem1, 0, LEN, 55, sizeof(wchar_t));

    /*--------------------------------------------------*/

    for (i = 0; i < LEN; i++) {
        mem1[i] = 25;
    }
    for (i = 10; i < LEN - 10; i++) {
        mem1[i] = 35;
    }

    /* overlap move */
    len = 20;
    rc = wmemmove_s(&mem1[0], len, &mem1[10], len);
    ERR(EOK); /* and copied */
    EXPMEM(mem1, 0, len, 35, sizeof(wchar_t));

    /*--------------------------------------------------*/

    for (i = 0; i < LEN; i++) {
        mem1[i] = 25;
    }
    for (i = 10; i < LEN - 10; i++) {
        mem1[i] = 35;
    }

    /* overlap move */
    len = 20;
    rc = wmemmove_s(&mem1[10], len, &mem1[0], len);
    ERR(EOK); /* and copied */
    EXPMEM(mem1, 0, 10, 25, sizeof(wchar_t));

    /*--------------------------------------------------*/

    /*--------------------------------------------------*/
    /* hidden sizes: reach the BOS_UNKNOWN and srcbos branches */
    if (!use_msvcrt) {
        static volatile size_t hcnt = LEN + 1;
        static volatile size_t hbig = RSIZE_MAX_WMEM + 1;
        wchar_t *hp = (wchar_t *)malloc((LEN + 1) * sizeof(wchar_t));
        size_t hn = hcnt;

        if (!hp) {
            return errs + 1;
        }
        for (i = 0; i <= LEN; i++) {
            hp[i] = 33;
        }
        for (i = 0; i < LEN; i++) {
            mem2[i] = 44;
        }
        /* dmax exceeds max, unknown dest size */
        rc = wmemmove_s(hp, hbig, mem2, 1);
        ERR(ESLEMAX);
        EXPMEM(hp, 0, LEN + 1, 33, sizeof(wchar_t));

#ifdef HAVE___BUILTIN_OBJECT_SIZE
        /* count exceeds the known src size: cleared */
        rc = wmemmove_s(hp, hn, mem2, hn);
        ERR(EOVERFLOW);
        EXPMEM(hp, 0, hn, 0, sizeof(wchar_t));
#endif

        /* count * sizeof(wchar_t) wraps around: cleared, nothing copied */
        for (i = 0; i <= LEN; i++) {
            hp[i] = 33;
        }
        hbig = (size_t)-1 / sizeof(wchar_t) + 1 + 2;
        rc = wmemmove_s(hp, 2, mem2, hbig);
        ERR(ESLEMAX);
        EXPMEM(hp, 0, 2, 0, sizeof(wchar_t));
        EXPMEM(hp, 2, LEN + 1, 33, sizeof(wchar_t));
        /* dlen * sizeof(wchar_t) wraps around */
        rc = wmemmove_s(hp, hbig, mem2, 1);
        ERR(ESLEMAX);
        EXPMEM(hp, 2, LEN + 1, 33, sizeof(wchar_t));
        free(hp);
    }

    /* dlen is limited by RSIZE_MAX_WMEM wchar_t's, not by that in bytes.
       unknown dest size */
    if (!use_msvcrt) {
        static volatile size_t hbig = RSIZE_MAX_WMEM / sizeof(wchar_t) + 1;
        wchar_t *hp = (wchar_t *)malloc(hbig * sizeof(wchar_t));

        if (hp) {
            rc = wmemmove_s(hp, hbig, mem2, 1);
            ERR(EOK);
            free(hp);
        }
    }

    return (errs);
}
