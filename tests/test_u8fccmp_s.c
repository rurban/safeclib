/*------------------------------------------------------------------
 * test_u8fccmp_s
 * File 'extu8/u8fccmp_s.c'
 * Lines executed:91.30% of 92
 *------------------------------------------------------------------
 */

#include "test_private.h"
#include "safe_u8_lib.h"

#define LEN (128)

static char8_t str1[LEN];
static char8_t str2[LEN];
int test_u8fccmp_s(void);

int test_u8fccmp_s(void) {
    errno_t rc;
    int result;
    int errs = 0;

    /*--------------------------------------------------*/

#ifndef HAVE_CT_BOS_OVR
    EXPECT_BOS("empty dest")
    rc = u8fccmp_s(NULL, LEN, str2, &result);
    ERR(ESNULLP)

    EXPECT_BOS("empty src")
    rc = u8fccmp_s(str1, LEN, NULL, &result);
    ERR(ESNULLP)

    EXPECT_BOS("empty resultp")
    rc = u8fccmp_s(str1, LEN, str2, NULL);
    ERR(ESNULLP)

    EXPECT_BOS("empty dest or dmax")
    rc = u8fccmp_s(str1, 0, str2, &result);
    ERR(ESZEROL)
#endif

    /*--------------------------------------------------*/

    strcpy((char *)str1, "Hello");
    strcpy((char *)str2, "hello");

    /* ASCII foldcase makes the strings equal */
    rc = u8fccmp_s(str1, LEN, str2, &result);
    ERR(EOK)
    if (result != 0) {
        debug_printf("%s %u  result=%d, expected 0\n", __FUNCTION__, __LINE__,
                     result);
        errs++;
    }

    strcpy((char *)str2, "help");

    rc = u8fccmp_s(str1, LEN, str2, &result);
    ERR(EOK)
    if (result >= 0) {
        debug_printf("%s %u  result=%d, expected <0\n", __FUNCTION__, __LINE__,
                     result);
        errs++;
    }

    /* multibyte foldcase: U+00C9 (E-acute) folds against lowercase e-acute */
    strcpy((char *)str1, "caf\xC3\x89");
    strcpy((char *)str2, "caf\xC3\xA9");

    rc = u8fccmp_s(str1, LEN, str2, &result);
    ERR(EOK)
    if (result != 0) {
        debug_printf("%s %u  result=%d, expected 0\n", __FUNCTION__, __LINE__,
                     result);
        errs++;
    }

    /* multibyte foldcase: folded U+00C9 (e-acute) sorts after plain 'e' */
    strcpy((char *)str2, "cafe");

    rc = u8fccmp_s(str1, LEN, str2, &result);
    ERR(EOK)
    if (result <= 0) {
        debug_printf("%s %u  result=%d, expected >0\n", __FUNCTION__, __LINE__,
                     result);
        errs++;
    }

    /*--------------------------------------------------*/

    /* canonical equivalence + fold-case combined: precomposed uppercase
       E-acute vs. decomposed lowercase e + combining acute must compare
       equal, since u8fccmp_s normalizes to NFC before fold-casing */
    strcpy((char *)str1, "CAF\xC3\x89");
    strcpy((char *)str2, "cafe\xCC\x81");

    rc = u8fccmp_s(str1, LEN, str2, &result);
    ERR(EOK)
    if (result != 0) {
        debug_printf("%s %u  result=%d, expected 0 (case+norm equal)\n",
                     __FUNCTION__, __LINE__, result);
        errs++;
    }

    /*--------------------------------------------------*/

    /* empty strings (minimum normalization scratch size) */
    str1[0] = 0;
    str2[0] = 0;
    rc = u8fccmp_s(str1, LEN, str2, &result);
    ERR(EOK)
    if (result != 0) {
        debug_printf("%s %u  result=%d, expected 0\n", __FUNCTION__, __LINE__,
                     result);
        errs++;
    }
    strcpy((char *)str2, "a");
    rc = u8fccmp_s(str1, LEN, str2, &result);
    ERR(EOK)
    if (result >= 0) {
        debug_printf("%s %u  result=%d, expected <0\n", __FUNCTION__, __LINE__,
                     result);
        errs++;
    }
    rc = u8fccmp_s(str2, LEN, str1, &result);
    ERR(EOK)
    if (result <= 0) {
        debug_printf("%s %u  result=%d, expected >0\n", __FUNCTION__, __LINE__,
                     result);
        errs++;
    }

    /*--------------------------------------------------*/

    /* codepoint beyond U+10FFFF in dest or src is illegal utf-8 */
    strcpy((char *)str1, "a\xF4\x90\x80\x80");
    strcpy((char *)str2, "a");
    rc = u8fccmp_s(str1, LEN, str2, &result);
    ERR(EILSEQ)
    rc = u8fccmp_s(str2, LEN, str1, &result);
    ERR(EILSEQ)

    /* a stray continuation byte does not end the string */
    strcpy((char *)str1, "Admin\x80"
                         "evil");
    strcpy((char *)str2, "admin");
    rc = u8fccmp_s(str1, LEN, str2, &result);
    ERR(EILSEQ)
    rc = u8fccmp_s(str2, LEN, str1, &result);
    ERR(EILSEQ)

    /* truncated trailing sequence: must not decode over the terminator */
    {
        static volatile size_t tsize = 5;
        char8_t *tbuf = (char8_t *)malloc(tsize);
        if (tbuf) {
            memcpy(tbuf, "caf\xE9", 5);
            strcpy((char *)str2, "cafe");
            rc = u8fccmp_s(tbuf, tsize, str2, &result);
            ERR(EILSEQ)
            rc = u8fccmp_s(str2, LEN, tbuf, &result);
            ERR(EILSEQ)
            memcpy(tbuf, "\xF0", 2);
            rc = u8fccmp_s(tbuf, 2, str2, &result);
            ERR(EILSEQ)
            free(tbuf);
        }
    }

    /*--------------------------------------------------*/

    /* long strings need heap scratch buffers (> 128 bytes normalized) */
    {
        static char8_t big1[400], big2[400];
        memset(big1, 'A', 300);
        big1[300] = 0;
        memset(big2, 'a', 300);
        big2[300] = 0;
        rc = u8fccmp_s(big1, sizeof(big1), big2, &result);
        ERR(EOK)
        if (result != 0) {
            debug_printf("%s %u  result=%d, expected 0\n", __FUNCTION__,
                         __LINE__, result);
            errs++;
        }
        big2[299] = 'b';
        rc = u8fccmp_s(big1, sizeof(big1), big2, &result);
        ERR(EOK)
        if (result >= 0) {
            debug_printf("%s %u  result=%d, expected <0\n", __FUNCTION__,
                         __LINE__, result);
            errs++;
        }

        /* illegal codepoint after heap allocation of dest, or of src */
        big1[10] = (char8_t)0xF4;
        big1[11] = (char8_t)0x90;
        big1[12] = (char8_t)0x80;
        big1[13] = (char8_t)0x80;
        rc = u8fccmp_s(big1, sizeof(big1), str2, &result);
        ERR(EILSEQ)
        rc = u8fccmp_s(str2, LEN, big1, &result);
        ERR(EILSEQ)
        rc = u8fccmp_s(big2, sizeof(big2), big1, &result);
        ERR(EILSEQ)
    }

    /*--------------------------------------------------*/

    /* unknown dest size: dmax > RSIZE_MAX_STR */
    {
        static volatile size_t usize = 16;
        char8_t *ubuf = (char8_t *)malloc(usize);
        if (ubuf) {
            strcpy((char *)ubuf, "Ab");
            strcpy((char *)str2, "aB");
            rc = u8fccmp_s(ubuf, RSIZE_MAX_STR + 1, str2, &result);
            ERR(ESLEMAX)
            rc = u8fccmp_s(ubuf, usize, str2, &result);
            ERR(EOK)
            if (result != 0) {
                debug_printf("%s %u  result=%d, expected 0\n", __FUNCTION__,
                             __LINE__, result);
                errs++;
            }
            free(ubuf);
        }
    }

    /* only the first dmax bytes of dest are compared, nothing is read
       past them */
    {
        static volatile size_t usize = 3;
        char8_t *ubuf = (char8_t *)malloc(usize);
        if (ubuf) {
            memcpy(ubuf, "ABC", 3);
            strcpy((char *)str2, "abc");
            rc = u8fccmp_s(ubuf, usize, str2, &result);
            ERR(EOK)
            if (result != 0) {
                debug_printf("%s %u  result=%d, expected 0\n", __FUNCTION__,
                             __LINE__, result);
                errs++;
            }
            strcpy((char *)str2, "abcd");
            rc = u8fccmp_s(ubuf, usize, str2, &result);
            ERR(EOK)
            if (result >= 0) {
                debug_printf("%s %u  result=%d, expected <0\n", __FUNCTION__,
                             __LINE__, result);
                errs++;
            }
            free(ubuf);
        }
        strcpy((char *)str1, "ABCX");
        strcpy((char *)str2, "abc");
        rc = u8fccmp_s(str1, 3, str2, &result);
        ERR(EOK)
        if (result != 0) {
            debug_printf("%s %u  result=%d, expected 0\n", __FUNCTION__,
                         __LINE__, result);
            errs++;
        }
        /* dmax splits a multi-byte character */
        strcpy((char *)str1, "ab\xC3\xA9");
        rc = u8fccmp_s(str1, 3, str2, &result);
        ERR(EILSEQ)
    }

    /* strings of RSIZE_MAX_STR/4 bytes and more. u8norm_s needs some room
       for the last character */
    {
        static char8_t max1[RSIZE_MAX_STR], max2[RSIZE_MAX_STR];
        static const rsize_t lens[] = {RSIZE_MAX_STR / 4 - 1, RSIZE_MAX_STR / 4,
                                       RSIZE_MAX_STR - 16};
        size_t i;
        for (i = 0; i < sizeof(lens) / sizeof(lens[0]); i++) {
            memset(max1, 'A', lens[i]);
            max1[lens[i]] = 0;
            memset(max2, 'a', lens[i]);
            max2[lens[i]] = 0;
            rc = u8fccmp_s(max1, sizeof(max1), max2, &result);
            ERR(EOK)
            if (result != 0) {
                debug_printf("%s %u  result=%d, expected 0\n", __FUNCTION__,
                             __LINE__, result);
                errs++;
            }
            max2[lens[i] - 1] = 'b';
            rc = u8fccmp_s(max1, sizeof(max1), max2, &result);
            ERR(EOK)
            if (result >= 0) {
                debug_printf("%s %u  result=%d, expected <0\n", __FUNCTION__,
                             __LINE__, result);
                errs++;
            }
        }
        /* src not terminated within RSIZE_MAX_STR */
        memset(max2, 'a', sizeof(max2));
        rc = u8fccmp_s(max1, sizeof(max1), max2, &result);
        ERR(ESUNTERM)
    }

    return (errs);
}

int main(void) { return (test_u8fccmp_s()); }
