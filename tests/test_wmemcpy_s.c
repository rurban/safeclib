/*------------------------------------------------------------------
 * test_wmemcpy_s
 * File 'wchar/wmemcpy_s.c'
 * Lines executed:100.00% of 30
 *
 *------------------------------------------------------------------
 */

#include "test_private.h"
#include "test_expmem.h"

#ifdef HAVE_WMEMCPY_S
#define HAVE_NATIVE 1
#else
#define HAVE_NATIVE 0
#endif
#include "test_msvcrt.h"

#define LEN (1024)

int main(void) {
    errno_t rc;
    uint32_t len;
    uint32_t i;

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
    rc = wmemcpy_s(NULL, LEN, mem2, LEN);
    init_msvcrt(rc == ESNULLP, &use_msvcrt);
    ERR_MSVC(ESNULLP, EINVAL); /* and untouched */
    EXPMEM(mem1, 0, LEN, 33, sizeof(wchar_t));
    /*--------------------------------------------------*/

    for (i = 0; i < LEN; i++) {
        mem1[i] = 33;
    }
    EXPECT_BOS("dest overflow or empty")
    rc = wmemcpy_s(mem1, 0, mem2, LEN);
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
    rc = wmemcpy_s(mem1, RSIZE_MAX_WMEM + 1, mem2, LEN);
    ERR_MSVC(ESLEMAX, 0); /* and untouched */
    if (!use_msvcrt)
        EXPMEM(mem1, 0, LEN, 33, sizeof(wchar_t));

    /*--------------------------------------------------*/

    for (i = 0; i < LEN; i++) {
        mem1[i] = 33;
    }
    EXPECT_BOS("src overflow or empty")
    rc = wmemcpy_s(mem1, LEN, NULL, LEN);
    ERR_MSVC(ESNULLP, EINVAL); /* and cleared */
    EXPMEM(mem1, 0, LEN, 0, sizeof(wchar_t));
    /*--------------------------------------------------*/

    for (i = 0; i < LEN; i++) {
        mem1[i] = 33;
    }
    EXPECT_BOS("src overflow or empty")
    rc = wmemcpy_s(mem1, LEN, mem2, RSIZE_MAX_WMEM + 1);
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
    rc = wmemcpy_s(mem1, 10, mem2, 0);
    ERR(EOK); /* and untouched */
    EXPMEM(mem1, 0, 10, 33, sizeof(wchar_t));

    rc = wmemcpy_s(NULL, 10, mem2, 0);
    ERR(EOK);

    /*--------------------------------------------------*/

    for (i = 0; i < LEN; i++) {
        mem1[i] = 33;
    }
    for (i = 0; i < LEN; i++) {
        mem2[i] = 44;
    }

    len = 1;
    rc = wmemcpy_s(mem1, len, mem2, len);
    ERR(EOK); /* and copied */
    EXPMEM(mem1, 0, len, 44, sizeof(wchar_t));

    /*--------------------------------------------------*/

    for (i = 0; i < LEN; i++) {
        mem1[i] = 33;
    }
    for (i = 0; i < LEN; i++) {
        mem2[i] = 44;
    }

    len = 2;
    rc = wmemcpy_s(mem1, len, mem2, len);
    ERR(EOK); /* and copied */
    EXPMEM(mem1, 0, len, 44, sizeof(wchar_t));

    /*--------------------------------------------------*/

    for (i = 0; i < LEN; i++) {
        mem1[i] = 33;
    }
    for (i = 0; i < LEN; i++) {
        mem2[i] = 44;
    }

    /* slen greater than dmax */
    len = LEN / sizeof(wchar_t);
    rc = wmemcpy_s(mem1, len, mem2, LEN);
    ERR_MSVC(ESNOSPC, ERANGE); /* and cleared */
    /* verify mem1 was zeroed */
    EXPMEM(mem1, 0, len, 0, sizeof(wchar_t));

    /*--------------------------------------------------*/

    for (i = 0; i < LEN; i++) {
        mem1[i] = 33;
    }
    for (i = 0; i < LEN; i++) {
        mem2[i] = 44;
    }

    rc = wmemcpy_s(mem1, LEN, mem2, 0);
    ERR(EOK); /* and untouched */
    EXPMEM(mem1, 0, LEN, 33, sizeof(wchar_t));

    /*--------------------------------------------------*/

#ifndef HAVE_CT_BOS_OVR
    for (i = 0; i < LEN; i++) {
        mem1[i] = 33;
    }
    for (i = 0; i < LEN; i++) {
        mem2[i] = 44;
    }

    EXPECT_BOS("src overflow or empty")
    rc = wmemcpy_s(mem1, LEN, mem2, RSIZE_MAX_MEM16 + 1);
    ERR_MSVC(ESLEMAX, ERANGE); /* and cleared */
    EXPMEM(mem1, 0, LEN, 0, sizeof(wchar_t));
#endif
    /*--------------------------------------------------*/

    for (i = 0; i < LEN; i++) {
        mem1[i] = 55;
    }
    for (i = 0; i < LEN; i++) {
        mem2[i] = 65;
    }

    /* same ptr - no move */
    GCC_PUSH_WARN_RESTRICT
    rc = wmemcpy_s(mem1, LEN, mem1, LEN);
    GCC_POP_WARN_RESTRICT
    ERR(EOK); /* and untouched */
    EXPMEM(mem1, 0, LEN, 55, sizeof(wchar_t));
    /*--------------------------------------------------*/

    for (i = 0; i < 100; i++) {
        mem1[i] = 25;
    }
    for (i = 10; i < 100; i++) {
        mem1[i] = 35;
    }

    /* overlap */
    rc = wmemcpy_s(&mem1[0], 100, &mem1[10], 100);
    ERR_MSVC(ESOVRLP, 0);
    if (!use_msvcrt) {
        /* verify mem1 was zeroed */
        EXPMEM(mem1, 0, 100, 0, sizeof(wchar_t));
    }

    /*--------------------------------------------------*/

    for (i = 0; i < 100; i++) {
        mem1[i] = 25;
    }
    for (i = 10; i < 100; i++) {
        mem1[i] = 45;
    }

    /* overlap error */
    rc = wmemcpy_s(&mem1[10], 100, &mem1[0], 100);
    ERR_MSVC(ESOVRLP, 0);
    if (!use_msvcrt) {
        /* verify mem1 was zeroed */
        EXPMEM(mem1, 10, 100, 0, sizeof(wchar_t));
    }

    /*--------------------------------------------------*/

    for (i = 0; i < LEN; i++) {
        mem1[i] = 33;
    }
    for (i = 0; i < LEN; i++) {
        mem2[i] = 44;
    }

    rc = wmemcpy_s(mem1, LEN, mem2, LEN / 2);
    ERR(EOK); /* and copied */
    EXPMEM(mem1, 0, LEN / 2, 44, sizeof(wchar_t));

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
        rc = wmemcpy_s(hp, hbig, mem2, 1);
        ERR(ESLEMAX);
        EXPMEM(hp, 0, LEN + 1, 33, sizeof(wchar_t));

#ifdef HAVE___BUILTIN_OBJECT_SIZE
        /* count exceeds the known src size: cleared */
        rc = wmemcpy_s(hp, hn, mem2, hn);
        ERR(EOVERFLOW);
        EXPMEM(hp, 0, hn, 0, sizeof(wchar_t));
#endif

        /* count * sizeof(wchar_t) wraps around: cleared, nothing copied */
        for (i = 0; i <= LEN; i++) {
            hp[i] = 33;
        }
        hbig = (size_t)-1 / sizeof(wchar_t) + 1 + 2;
        rc = wmemcpy_s(hp, 2, mem2, hbig);
        ERR(ESLEMAX);
        EXPMEM(hp, 0, 2, 0, sizeof(wchar_t));
        EXPMEM(hp, 2, LEN + 1, 33, sizeof(wchar_t));
        /* dlen * sizeof(wchar_t) wraps around */
        rc = wmemcpy_s(hp, hbig, mem2, 1);
        ERR(ESLEMAX);
        EXPMEM(hp, 2, LEN + 1, 33, sizeof(wchar_t));
        free(hp);
    }

    /* constraints already proven at compile-time: unchecked variant */
    for (i = 0; i < LEN; i++) {
        mem1[i] = 33;
        mem2[i] = 44;
    }
    rc = _wmemcpy_s_uchk(mem1, 10, mem2, 10);
    ERR(EOK);
    EXPMEM(mem1, 0, 10, 44, sizeof(wchar_t));
    EXPMEM(mem1, 10, LEN, 33, sizeof(wchar_t));

    for (i = 0; i < 100; i++) {
        mem1[i] = 35;
    }
    rc = _wmemcpy_s_uchk(&mem1[0], 50, &mem1[10], 50);
    ERR(ESOVRLP);
    EXPMEM(mem1, 0, 50, 0, sizeof(wchar_t));

    return (errs);
}
