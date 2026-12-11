/*------------------------------------------------------------------
 * test_memcmp32_s
 * File 'extmem/memcmp32_s.c'
 * Lines executed:100.00% of 57
 *
 *------------------------------------------------------------------
 */

#include "test_private.h"
#include "safe_mem_lib.h"

#define LEN (128)

static volatile size_t vrmm = RSIZE_MAX_MEM32 + 1;

int main(void) {
    errno_t rc;
    uint32_t len;
    int ind;
    uint32_t i;

    uint32_t mem1[LEN];
    uint32_t mem2[LEN];
    int errs = 0;

    /*--------------------------------------------------*/

#ifndef HAVE_CT_BOS_OVR
    EXPECT_BOS("empty dest")
    rc = memcmp32_s(NULL, LEN, mem2, LEN, &ind);
    ERR(ESNULLP);

    EXPECT_BOS("empty src")
    rc = memcmp32_s(mem1, LEN, NULL, LEN, &ind);
    ERR(ESNULLP);

    EXPECT_BOS("empty diff")
    rc = memcmp32_s(mem1, LEN, mem2, LEN, NULL);
    ERR(ESNULLP);

    /*--------------------------------------------------*/

    EXPECT_BOS("empty dest or dlen * 4") EXPECT_BOS("slen overflow >dlen")
    rc = memcmp32_s(mem1, 0, mem2, LEN, &ind);
    ERR(ESZEROL);

    EXPECT_BOS("empty src or slen * 4")
    rc = memcmp32_s(mem1, LEN, mem2, 0, &ind);
    ERR(ESZEROL);

    /*--------------------------------------------------*/

    EXPECT_BOS("dest overflow")
    rc = memcmp32_s(mem1, RSIZE_MAX_MEM + 1, mem2, LEN, &ind);
    ERR(ESLEMAX);

    EXPECT_BOS("src overflow") EXPECT_BOS("slen overflow >dlen")
    rc = memcmp32_s(mem1, LEN, mem2, RSIZE_MAX_MEM + 1, &ind);
    ERR(ESLEMAX);

#ifdef HAVE___BUILTIN_OBJECT_SIZE
    EXPECT_BOS("src overflow") EXPECT_BOS("slen overflow >dlen")
    rc = memcmp32_s(mem1, LEN, mem2, LEN + 1, &ind);
    ERR(EOVERFLOW);
#endif

    /*--------------------------------------------------*/

    EXPECT_BOS("slen overflow >dlen")
    rc = memcmp32_s(mem1, LEN - 1, mem2, LEN, &ind);
    ERR(ESNOSPC);

#endif

    /*--------------------------------------------------*/
    /* undetected at compile-time, but still doing
       run-time object_size checks */

    len = RSIZE_MAX_MEM32 + 1;
    rc = memcmp32_s(mem1, LEN, mem2, len, &ind);
    ERR(ESLEMAX);

#ifdef HAVE___BUILTIN_OBJECT_SIZE
    len = LEN + 1;
    rc = memcmp32_s(mem1, LEN, mem2, len, &ind);
    ERR(EOVERFLOW);
#endif

    /*--------------------------------------------------*/

    /* short cut */
    rc = memcmp32_s(mem1, LEN, mem1, LEN, &ind);
    ERR(EOK);
    INDZERO();

    /*--------------------------------------------------*/

    for (i = 0; i < LEN; i++) {
        mem1[i] = i;
    }
    for (i = 0; i < LEN; i++) {
        mem2[i] = i;
    }

    len = 1;
    rc = memcmp32_s(mem1, len, mem2, len, &ind);
    ERR(EOK);
    INDZERO();
    ind = memcmp(mem1, mem2, len * 4);
    if (ind != 0) {
        debug_printf("%s %u  Ind=%d  rc=%u \n", __FUNCTION__, __LINE__, ind,
                     rc);
        errs++;
    }

    /*--------------------------------------------------*/

    for (i = 0; i < LEN; i++) {
        mem1[i] = i;
    }
    for (i = 0; i < LEN; i++) {
        mem2[i] = i;
    }

    len = 2;
    rc = memcmp32_s(mem1, len, mem2, len, &ind);
    ERR(EOK);
    INDZERO();
    ind = memcmp(mem1, mem2, len * 4);
    if (ind != 0) {
        debug_printf("%s %u  Ind=%d  rc=%u \n", __FUNCTION__, __LINE__, ind,
                     rc);
        errs++;
    }
    /*--------------------------------------------------*/

    for (i = 0; i < LEN; i++) {
        mem1[i] = i;
    }
    for (i = 0; i < LEN; i++) {
        mem2[i] = i;
    }

    rc = memcmp32_s(mem1, LEN, mem2, LEN, &ind);
    ERR(EOK);
    INDZERO();
    ind = memcmp(mem1, mem2, LEN * 4);
    if (ind != 0) {
        debug_printf("%s %u  Ind=%d  rc=%u \n", __FUNCTION__, __LINE__, ind,
                     rc);
        errs++;
    }
    /*--------------------------------------------------*/

    for (i = 0; i < LEN; i++) {
        mem1[i] = i;
    }
    for (i = 0; i < LEN; i++) {
        mem2[i] = i;
    }

    for (i = 10; i < LEN - 10; i++) {
        mem2[i] = 5;
    }

    rc = memcmp32_s(mem1, LEN, mem2, LEN, &ind);
    ERR(EOK);
    INDCMP(<= 0);

    /* the sign with a difference above INT_MAX */
    mem1[0] = 0x80000001U;
    mem2[0] = 0;
    rc = memcmp32_s(mem1, 1, mem2, 1, &ind);
    ERR(EOK);
    INDCMP(<= 0);
    rc = memcmp32_s(mem2, 1, mem1, 1, &ind);
    ERR(EOK);
    INDCMP(>= 0);

    /*--------------------------------------------------*/

    /*--------------------------------------------------*/
    /* unknown dest and src sizes, hidden from the compiler */
    {
        static volatile size_t xhsz = 64 * sizeof(uint32_t);
        uint32_t *xhp = (uint32_t *)malloc(xhsz);
        uint32_t *xhs = (uint32_t *)malloc(xhsz);
        int xdiff = 5;

        if (!xhp || !xhs) {
            free(xhp);
            free(xhs);
            return errs + 1;
        }
        memset(xhp, 1, xhsz);
        memset(xhs, 1, xhsz);

        /* unknown dest too large */
        rc = memcmp32_s(xhp, RSIZE_MAX_MEM32 + 1, xhs, 8, &xdiff);
        ERR(ESLEMAX);
        if (xdiff != -1) {
            debug_printf("%s %u  diff=%d\n", __FUNCTION__, __LINE__, xdiff);
            errs++;
        }

        /* unknown src too large, known dest */
        rc = memcmp32_s(mem1, LEN, xhs, vrmm, &xdiff);
        ERR(ESLEMAX);

        /* both unknown */
        rc = memcmp32_s(xhp, 64, xhs, 64, &xdiff);
        ERR(EOK);
        if (xdiff != 0) {
            debug_printf("%s %u  diff=%d\n", __FUNCTION__, __LINE__, xdiff);
            errs++;
        }
        xhs[63] = 2;
        rc = memcmp32_s(xhp, 64, xhs, 64, &xdiff);
        ERR(EOK);
        if (xdiff == 0) {
            debug_printf("%s %u  diff=%d\n", __FUNCTION__, __LINE__, xdiff);
            errs++;
        }

#ifdef HAVE___BUILTIN_OBJECT_SIZE
        /* known dest, dlen larger than dest but not larger than max */
        {
            static volatile size_t xbig = LEN + 1;
            rc = memcmp32_s(mem1, xbig, mem2, 1, &xdiff);
            ERR(EOVERFLOW);
        }
        /* known dest and src, dlen*4 and slen*4 wrap to their sizes */
        {
            static volatile size_t xwrap =
                ((size_t)1 << (sizeof(size_t) * 8 - 2)) | LEN;
            xdiff = 5;
            rc = memcmp32_s(mem1, xwrap, mem2, xwrap, &xdiff);
            ERR(ESLEMAX);
            if (xdiff != -1) {
                debug_printf("%s %u  diff=%d\n", __FUNCTION__, __LINE__,
                             xdiff);
                errs++;
            }
            /* unknown src with a valid slen */
            rc = memcmp32_s(mem1, xwrap, xhs, 64, &xdiff);
            ERR(ESLEMAX);
        }
#endif
        free(xhp);
        free(xhs);
    }

    return (errs);
}
