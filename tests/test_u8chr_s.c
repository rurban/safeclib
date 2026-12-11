/*------------------------------------------------------------------
 * test_u8chr_s
 * File 'extu8/u8chr_s.c'
 * Lines executed:100.00% of 20
 *------------------------------------------------------------------
 */

#include "test_private.h"
#include "safe_u8_lib.h"

#define LEN (128)

static char8_t str[LEN];
int test_u8chr_s(void);

int test_u8chr_s(void) {
    errno_t rc;
    char8_t *sub;
    int errs = 0;

    /*--------------------------------------------------*/

#ifndef HAVE_CT_BOS_OVR
    EXPECT_BOS("empty dest")
    rc = u8chr_s(NULL, LEN, 0, &sub);
    ERR(ESNULLP)
    SUBNULL()

    EXPECT_BOS("empty resultp")
    rc = u8chr_s(str, LEN, 0, NULL);
    ERR(ESNULLP)

    EXPECT_BOS("empty dest or dmax")
    rc = u8chr_s(str, 0, 0, &sub);
    ERR(ESZEROL)
    SUBNULL()

    EXPECT_BOS("dest overflow")
    rc = u8chr_s(str, RSIZE_MAX_STR + 1, 0, &sub);
    ERR(ESLEMAX)
    SUBNULL()

    EXPECT_BOS("ch overflow >255")
    rc = u8chr_s(str, LEN, 256, &sub);
    ERR(ESLEMAX)
    SUBNULL()
#endif

    /*--------------------------------------------------*/

    strcpy((char *)str, "h\xC3\xA9llo world");

    /* at beginning */
    rc = u8chr_s(str, LEN, 'h', &sub);
    ERR(EOK)
    PTREQ(sub, &str[0])

    /* in the middle */
    rc = u8chr_s(str, LEN, 'o', &sub);
    ERR(EOK)
    PTREQ(sub, &str[5])

    /* not found */
    rc = u8chr_s(str, LEN, 'z', &sub);
    ERR(ESNOTFND)
    SUBNULL()

    /* the terminating NUL is a valid search target */
    rc = u8chr_s(str, LEN, 0, &sub);
    ERR(EOK)
    PTREQ(sub, &str[strlen((char *)str)])

    /*--------------------------------------------------*/

    /* found, but beyond dmax: reported as not found */
    strcpy((char *)str, "abc");
    rc = u8chr_s(str, 1, 'c', &sub);
    ERR(ESNOTFND)
    SUBNULL()

    /*--------------------------------------------------*/

    /* unknown dest size: dmax > RSIZE_MAX_STR */
    {
        static volatile size_t usize = 16;
        char8_t *ubuf = (char8_t *)malloc(usize);
        if (ubuf) {
            strcpy((char *)ubuf, "abc");
            rc = u8chr_s(ubuf, RSIZE_MAX_STR + 1, 'b', &sub);
            ERR(ESLEMAX)
            SUBNULL()
            rc = u8chr_s(ubuf, usize, 'b', &sub);
            ERR(EOK)
            PTREQ(sub, &ubuf[1])
            free(ubuf);
        }
    }

    /*--------------------------------------------------*/

    /* dest is not searched past dmax */
    {
        static volatile size_t usize = 3;
        char8_t *ubuf = (char8_t *)malloc(usize);
        if (ubuf) {
            memcpy(ubuf, "abc", 3);
            rc = u8chr_s(ubuf, usize, 'z', &sub);
            ERR(ESNOTFND)
            rc = u8chr_s(ubuf, usize, 0, &sub);
            ERR(ESNOTFND)
            rc = u8chr_s(ubuf, usize, 'c', &sub);
            ERR(EOK)
            if (sub != ubuf + 2) {
                debug_printf("%s %u  sub=%p, expected %p\n", __FUNCTION__,
                             __LINE__, (void *)sub, (void *)(ubuf + 2));
                errs++;
            }
            free(ubuf);
        }
        /* a match at dest[dmax] is outside */
        strcpy((char *)str, "abcz");
        rc = u8chr_s(str, 3, 'z', &sub);
        ERR(ESNOTFND)
        if (sub) {
            debug_printf("%s %u  sub=%p, expected NULL\n", __FUNCTION__,
                         __LINE__, (void *)sub);
            errs++;
        }
    }

    return (errs);
}

int main(void) { return (test_u8chr_s()); }
