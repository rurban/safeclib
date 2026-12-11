/*------------------------------------------------------------------
 * test_strstr_s
 * File 'extstr/strstr_s.c'
 * Lines executed:100.00% of 50
 *
 *------------------------------------------------------------------
 */

#include "test_private.h"
#include "safe_str_lib.h"

#define LEN (128)
#define SHORT_LEN (5)

static char str1[LEN];
static char str2[LEN];
int test_strstr_s(void);

int test_strstr_s(void) {
    errno_t rc;
    char *sub;
    char *std_sub;

    rsize_t len1;
    rsize_t len2;
    int errs = 0;

    /*--------------------------------------------------*/

#ifndef HAVE_CT_BOS_OVR
    EXPECT_BOS("empty dest")
    rc = strstr_s(NULL, LEN, str2, LEN, &sub);
    ERR(ESNULLP)
    SUBNULL()

    EXPECT_BOS("empty src")
    rc = strstr_s(str1, LEN, NULL, LEN, &sub);
    ERR(ESNULLP)
    SUBNULL()

    EXPECT_BOS("empty substringp")
    rc = strstr_s(str1, LEN, str2, LEN, NULL);
    ERR(ESNULLP)

    EXPECT_BOS("empty dest or dmax")
    rc = strstr_s(str1, 0, str2, LEN, &sub);
    ERR(ESZEROL)
    SUBNULL()

    EXPECT_BOS("dest overflow")
    rc = strstr_s(str1, RSIZE_MAX_STR + 1, str2, LEN, &sub);
    ERR(ESLEMAX)
    SUBNULL()

    EXPECT_BOS("src overflow")
    rc = strstr_s(str1, LEN, str2, RSIZE_MAX_STR + 1, &sub);
    ERR(ESLEMAX)
    SUBNULL()

#ifdef HAVE___BUILTIN_OBJECT_SIZE
    EXPECT_BOS("dest overflow")
    rc = strstr_s(str1, LEN + 1, str2, LEN, &sub);
    ERR(EOVERFLOW)
    SUBNULL()

    EXPECT_BOS("src overflow")
    rc = strstr_s(str1, LEN, str2, LEN + 1, &sub);
    ERR(EOVERFLOW)
    SUBNULL()
#endif

#endif /* HAVE_CT_BOS_OVR */

    /*--------------------------------------------------*/

    strcpy(str2, "a");
    rc = strstr_s(str1, LEN, str2, 0, &sub);
    ERR(ESZEROL)
    SUBNULL()

    strcpy(str1, "keep it all together");
    strcpy(str2, "keep");

    /* equality with restricted lengths (slen > dmax) */
    rc = strstr_s(str1, 3, str2, LEN, &sub);
    ERR(ESNOTFND)
    SUBNULL()

    /*--------------------------------------------------*/

    *str1 = '\0';
    *str2 = '\0';

    rc = strstr_s(str1, LEN, str2, LEN, &sub);
    ERR(EOK)
    PTREQ(sub, str1)

    /*--------------------------------------------------*/

    strcpy(str1, "keep it all together");
    *str2 = '\0';

    rc = strstr_s(str1, LEN, str2, LEN, &sub);
    ERR(EOK)
    PTREQ(sub, str1)

    /*--------------------------------------------------*/

    strcpy(str1, "keep it all together");
    strcpy(str2, "kee");

    /* substring at beginning */
    rc = strstr_s(str1, LEN, str2, LEN, &sub);
    ERR(EOK)
    PTREQ(sub, str1)

    /*--------------------------------------------------*/

    strcpy(str1, "keep it all together");
    strcpy(str2, "");

    /* allow slen = 0 with empty src */
    rc = strstr_s(str1, LEN, str2, 0, &sub);
    ERR(EOK)
    PTREQ(sub, str1)

    /*--------------------------------------------------*/

    strcpy(str1, "keep it all together");
    strcpy(str2, "eep it");

    /* substring in the middle - left */
    rc = strstr_s(str1, LEN, str2, LEN, &sub);
    ERR(EOK)
    PTREQ(sub, &str1[1])

    /*--------------------------------------------------*/

    strcpy(str1, "keep it all together");
    strcpy(str2, "ethe");

    /* substring in the middle - right */
    rc = strstr_s(str1, LEN, str2, LEN, &sub);
    ERR(EOK)
    PTREQ(sub, &str1[15])

    /*--------------------------------------------------*/
    // 012345678901234567890
    strcpy(str1, "keep it all together");
    strcpy(str2, "he");

    len1 = strlen(str1);
    len2 = strlen(str2);

    rc = strstr_s(str1, len1, str2, len2, &sub);
    ERR(EOK)
    PTREQ(sub, &str1[17])

    /*--------------------------------------------------*/

    strcpy(str1, "keep it all together");
    strcpy(str2, "er");

    len1 = strlen(str1);
    len2 = strlen(str2);

    rc = strstr_s(str1, len1, str2, len2, &sub);
    ERR(EOK)
    PTREQ(sub, &str1[18])

    /*--------------------------------------------------*/

    strcpy(str1, "keep it all together");
    strcpy(str2, "it all");

    rc = strstr_s(str1, 3, str2, LEN, &sub);
    ERR(ESNOTFND)
    SUBNULL()

    /*--------------------------------------------------*/

    strcpy(str1, "keep it all together");
    strcpy(str2, "it all");

    rc = strstr_s(str1, 45, str2, LEN, &sub);
    ERR(EOK)

    /*--------------------------------------------------*/

    strcpy(str1, "keep it all together");
    strcpy(str2, "it all");

    rc = strstr_s(str1, LEN, str2, 5, &sub);
    ERR(EOK)
    /*--------------------------------------------------*/

    strcpy(str1, "keep it all together");
    strcpy(str2, "1234");

    len1 = strlen(str1);

    rc = strstr_s(str1, len1, str2, LEN, &sub);
    ERR(ESNOTFND)
    SUBNULL()

    /*--------------------------------------------------*/

    strcpy(str1, "keep it all together");
    strcpy(str2, "it all");

    rc = strstr_s(str1, LEN, str2, 2, &sub);
    ERR(EOK)
    /*--------------------------------------------------*/

    strcpy(str1, "keep it all together");
    strcpy(str2, "eep");

    rc = strstr_s(str1, LEN, str2, LEN, &sub);
    ERR(EOK)
    PTREQ(sub, &str1[1])

    /* compare to legacy */
    std_sub = strstr(str1, str2);
    PTREQ(sub, std_sub)

    /*--------------------------------------------------*/

    /* exact-size buffers without null: no read at dest[dmax] or src[slen] */
    {
        char *hp = (char *)malloc(4);
        char *hs = (char *)malloc(3);

        if (!hp || !hs) {
            return errs + 1;
        }
        memcpy(hp, "abcd", 4);
        rc = strstr_s(hp, 4, "zz", 2, &sub);
        ERR(ESNOTFND)
        SUBNULL()

        memcpy(hs, "abc", 3);
        strcpy(str1, "xabc");
        rc = strstr_s(str1, LEN, hs, 3, &sub);
        ERR(EOK)
        PTREQ(sub, &str1[1])
        free(hp);
        free(hs);
    }

    /*--------------------------------------------------*/

    /* dmax > RSIZE_MAX_STR with unknown dest size (hidden from the compiler) */
    {
        static volatile size_t hsz = 16;
        char *hp = (char *)malloc(hsz);
        char *r;

        if (!hp) {
            return errs + 1;
        }
        memset(hp, 'x', hsz - 1);
        hp[hsz - 1] = '\0';
        rc = strstr_s(hp, RSIZE_MAX_STR + 1, "a", 1, &r);
        ERR(ESLEMAX)
        free(hp);
    }

    /*--------------------------------------------------*/

    /* slen > RSIZE_MAX_STR with unknown src size (hidden from the compiler) */
    {
        static volatile size_t hsz = 16;
        char *hp = (char *)malloc(hsz);
        char *hs = (char *)malloc(hsz);
        char *r;

        if (!hp || !hs) {
            return errs + 1;
        }
        memset(hp, 'x', hsz - 1);
        hp[hsz - 1] = '\0';
        memset(hs, 'y', hsz - 1);
        hs[hsz - 1] = '\0';
        rc = strstr_s(hp, 16, hs, RSIZE_MAX_STR + 1, &r);
        ERR(ESLEMAX)
        free(hp);
        free(hs);
    }

    /*--------------------------------------------------*/

    /* slen > dmax with unknown sizes: no strlen of dest or src */
    {
        static volatile size_t hsz = 4;
        static volatile size_t ssz = 8;
        char *hp = (char *)malloc(hsz);
        char *hs = (char *)malloc(ssz);
        char *r;

        if (!hp || !hs) {
            return errs + 1;
        }
        memcpy(hp, "abc", 4);
        memcpy(hs, "abcdefgh", 8); /* not terminated */
        rc = strstr_s(hp, 4, hs, 8, &r);
        ERR(ESNOTFND)
        PTRNULL(r)

        memcpy(hp, "abcd", 4); /* not terminated */
        memcpy(hs, "bcd", 4);
        rc = strstr_s(hp, 4, hs, 8, &r);
        ERR(EOK)
        PTREQ(r, &hp[1])
        free(hp);
        free(hs);
    }

    /*--------------------------------------------------*/

    return (errs);
}

#ifndef __KERNEL__
/* simple hack to get this to work for both userspace and Linux kernel,
   until a better solution can be created. */
int main(void) { return (test_strstr_s()); }
#endif
