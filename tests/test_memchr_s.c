/*------------------------------------------------------------------
 * test_memchr_s
 * File 'memchr_s.c'
 * Lines executed:100.00% of 19
 *
 *------------------------------------------------------------------
 */

#include "test_private.h"
#include "safe_mem_lib.h"

#define LEN (128)

static uint8_t mem[LEN];
int test_memchr_s(void);

#ifndef SAFECLIB_DISABLE_CONSTRAINT_HANDLER
static int hcalls;
static void count_handler(const char *msg, void *ptr, errno_t error) {
    (void)msg;
    (void)ptr;
    (void)error;
    hcalls++;
}
#endif

int test_memchr_s(void) {
    errno_t rc;
#ifndef HAVE_CT_BOS_OVR
    int ch;
#endif
    void *sub;
    void *std_sub;

    size_t len;
    int errs = 0;

    /*--------------------------------------------------*/

#ifndef HAVE_CT_BOS_OVR
    ch = 0;
    EXPECT_BOS("empty dest")
    rc = memchr_s(NULL, LEN, ch, &sub);
    ERR(ESNULLP);
    SUBNULL();

    EXPECT_BOS("empty resultp")
    rc = memchr_s(mem, LEN, ch, NULL);
    ERR(ESNULLP);

    /*--------------------------------------------------*/

    EXPECT_BOS("empty dest or dmax")
    rc = memchr_s(mem, 0, ch, &sub);
    ERR(ESZEROL)
    SUBNULL();

    /*--------------------------------------------------*/

    EXPECT_BOS("dest overflow")
    rc = memchr_s(mem, RSIZE_MAX_MEM + 1, ch, &sub);
    ERR(ESLEMAX)
    SUBNULL();

#ifdef HAVE___BUILTIN_OBJECT_SIZE
    EXPECT_BOS("dest overflow")
    rc = memchr_s(mem, LEN + 1, ch, &sub);
    ERR(EOVERFLOW)
    SUBNULL();
#endif

    EXPECT_BOS("ch overflow >255")
    rc = memchr_s(mem, LEN, 256, &sub);
    ERR(ESLEMAX)
    SUBNULL();
#endif

    /*--------------------------------------------------*/

    *mem = '\0';
    rc = memchr_s(mem, LEN, 0, &sub);
    ERR(EOK);
    PTREQ(sub, mem);

    /*--------------------------------------------------*/

    len = 20;
    /* 012345678901234567890 */
    memcpy(mem, "keep it all together", len);

    rc = memchr_s(mem, LEN, 0, &sub);
    ERR(EOK);
    PTREQ(sub, &mem[len]);

    /*--------------------------------------------------*/

    /* at beginning */
    rc = memchr_s(mem, LEN, 'k', &sub);
    ERR(EOK)
    PTREQ(sub, &mem[0]);

    /* in the middle - left */
    rc = memchr_s(mem, LEN, 'e', &sub);
    ERR(EOK)
    PTREQ(sub, &mem[1]);

    /* in the middle - right */
    rc = memchr_s(mem, LEN, 'o', &sub);
    ERR(EOK)
    PTREQ(sub, &mem[13]);

    /*--------------------------------------------------*/

    rc = memchr_s(mem, len, 'h', &sub);
    ERR(EOK)
    PTREQ(sub, &mem[17]);

    rc = memchr_s(mem, len, 'r', &sub);
    ERR(EOK)
    PTREQ(sub, &mem[19]);

    /*--------------------------------------------------*/

    rc = memchr_s(mem, 3, 'i', &sub);
    ERR(ESNOTFND)
    SUBNULL();

    rc = memchr_s(mem, LEN, 'i', &sub);
    ERR(EOK)

    /*--------------------------------------------------*/

    rc = memchr_s(mem, len, 1, &sub);
    ERR(ESNOTFND);
    SUBNULL();

    rc = memchr_s(mem, LEN, 'e', &sub);
    ERR(EOK)
    PTREQ(sub, &mem[1]);
    /* compare to legacy */
    std_sub = memchr(mem, 'e', LEN);
    PTREQ(sub, std_sub);

    /*--------------------------------------------------*/

    /*--------------------------------------------------*/
    /* unknown dest size, hidden from the compiler */
    {
        static volatile size_t xhsz = 64;
        char *xhp = (char *)malloc(xhsz);
        void *xres = &errs;

        if (!xhp) {
            return errs + 1;
        }
        memset(xhp, 'a', xhsz);
        xhp[10] = 'b';

        rc = memchr_s(xhp, RSIZE_MAX_MEM + 1, 'b', &xres);
        ERR(ESLEMAX);
        if (xres != NULL) {
            debug_printf("%s %u  result not cleared\n", __FUNCTION__, __LINE__);
            errs++;
        }

        rc = memchr_s(xhp, 64, 'b', &xres);
        ERR(EOK);
        if (xres != &xhp[10]) {
            debug_printf("%s %u  wrong result\n", __FUNCTION__, __LINE__);
            errs++;
        }
        free(xhp);
    }

#ifndef SAFECLIB_DISABLE_CONSTRAINT_HANDLER
    /*--------------------------------------------------*/
    /* violations are reported to the mem constraint handler */
    {
        static volatile int xch = 256;
        static void **volatile xnull = NULL;
        constraint_handler_t prev = set_mem_constraint_handler_s(count_handler);

        rc = memchr_s(mem, LEN, xch, &sub);
        ERR(ESLEMAX)
        SUBNULL();
        rc = memchr_s(mem, LEN, 'a', xnull);
        ERR(ESNULLP)
        if (hcalls != 2) {
            debug_printf("%s %u  mem handler calls=%d\n", __FUNCTION__,
                         __LINE__, hcalls);
            errs++;
        }
        (void)set_mem_constraint_handler_s(prev);
    }
#endif

    return (errs);
}

#ifndef __KERNEL__
/* simple hack to get this to work for both userspace and Linux kernel,
   until a better solution can be created. */
int main(void) { return (test_memchr_s()); }
#endif
