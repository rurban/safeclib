/*------------------------------------------------------------------
 * test_strcpyfld_s
 * File 'extstr/strcpyfld_s.c'
 * Lines executed:100.00% of 36
 *
 *------------------------------------------------------------------
 */

#include "test_private.h"
#include "safe_str_lib.h"

#define MAX (128)
#define LEN (128)

int main(void) {
    errno_t rc;
    uint32_t j;
    rsize_t len;
    rsize_t slen;

    char str1[LEN];
    char str2[LEN];
    int errs = 0;

    /*--------------------------------------------------*/
    strcpy(str1, "aaaaa");
    strcpy(str2, "bbb");
    len = 5;

#ifndef HAVE_CT_BOS_OVR
    EXPECT_BOS("dest overflow or empty")
    rc = strcpyfld_s(NULL, LEN, str2, LEN);
    ERR(ESNULLP);

    EXPECT_BOS("dest overflow or empty") EXPECT_BOS("slen overflow >dmax")
    rc = strcpyfld_s(str1, 0, str2, 5);
    ERR(ESZEROL); /* and untouched */
    EXPSTR(str1, "aaaaa");

    EXPECT_BOS("dest overflow or empty")
    rc = strcpyfld_s(str1, (RSIZE_MAX_STR + 1), str2, 5);
    ERR(ESLEMAX); /* and cleared */
    if (_BOS_KNOWN(str1)) {
      EXPSTR(str1, "");
      CHECK_SLACK(str1, 5);
    }

    strcpy(str1, "aaaaa");
    slen = len + 1; /* ESLEMAX over ESNOSPC */
    EXPECT_BOS("dest overflow or empty")
    rc = strcpyfld_s(str1, (RSIZE_MAX_STR + 1), str2, 6);
    ERR(ESLEMAX); /* and cleared */
    if (_BOS_KNOWN(str1)) {
      EXPSTR(str1, "");
      CHECK_SLACK(str1, 5);
    }

    strcpy(str1, "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa");
    EXPECT_BOS("src overflow or empty")
    rc = strcpyfld_s(str1, 5, NULL, 5);
    ERR(ESNULLP); /* and cleared */
    CHECK_SLACK(str1, 5);

    strcpy(str1, "aaaaa");
    EXPECT_BOS("slen overflow >dmax")
    rc = strcpyfld_s(str1, LEN - 1, str2, LEN);
    ERR(ESNOSPC); /* and cleared */
    CHECK_SLACK(str1, 5);
#endif

    /*--------------------------------------------------*/

    strcpy(str1, "aaaaa");
    strcpy(str2, "bbb");
    len = 5;

    rc = strcpyfld_s(str1, len - 1, str2, len);
    ERR(ESNOSPC); /* and cleared */
    CHECK_SLACK(str1, len - 1);

    /*--------------------------------------------------*/

    strcpy(str1, "aaaaa");
    len = 5;
    rc = strcpyfld_s(str1, len, str2, 0);
    ERR(EOK); /* and untouched */
    EXPSTR(str1, "aaaaa");

    rc = strcpyfld_s(NULL, len, str2, 0);
    ERR(EOK); /* and untouched */

    rc = strcpyfld_s(str1, 0, str2, 0);
    ERR(EOK); /* and untouched */
    EXPSTR(str1, "aaaaa");

    rc = strcpyfld_s(str1, len, NULL, 0);
    ERR(EOK); /* and untouched */
    EXPSTR(str1, "aaaaa");

    /*--------------------------------------------------*/

    strcpy(str1, "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa");
    len = 1;

    strcpy(str2, "bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb");
    slen = 1;
    str2[0] = '\0';

    rc = strcpyfld_s(str1, len, str2, slen);
    ERR(EOK)
    for (j = 0; j < len; j++) {
        if (str1[j] != str2[j]) {
            debug_printf("%s %u  diff s1[%" PRIu32 "]=%d  s2[%" PRIu32 "]=%d   rc=%u \n",
                         __FUNCTION__, __LINE__, j, str1[j], j, str2[j], rc);
            errs++;
        }
    }

    /*--------------------------------------------------*/

    strcpy(str1, "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa");
    len = 2;

    strcpy(str2, "bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb");
    slen = 2;
    str2[0] = '\0';

    rc = strcpyfld_s(str1, len, str2, slen);
    ERR(EOK)
    for (j = 0; j < len; j++) {
        if (str1[j] != str2[j]) {
            debug_printf("%s %u  diff s1[%" PRIu32 "]=%d  s2[%" PRIu32 "]=%d   rc=%u \n",
                         __FUNCTION__, __LINE__, j, str1[j], j, str2[j], rc);
            errs++;
        }
    }

    /*--------------------------------------------------*/

    strcpy(str1, "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa");
    len = 2;

    strcpy(str2, "bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb");
    slen = 2;

    rc = strcpyfld_s(str2, len, str1, slen);
    ERR(EOK)

    /*--------------------------------------------------*/

    strcpy(str1, "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa");
    len = 10;

    rc = strcpyfld_s(str1, len, &str1[5], 10);
    ERR(ESOVRLP); /* and cleared */
    CHECK_SLACK(str1, len);

    /*--------------------------------------------------*/

    strcpy(str1, "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa");
    len = 10;

    rc = strcpyfld_s(&str1[5], len, &str1[0], 10);
    ERR(ESOVRLP); /* and cleared */
    CHECK_SLACK(&str1[5], len);

    /*--------------------------------------------------*/

    /* src within the dmax chars of dest, behind the copied chars */
    memset(str1, 'x', LEN);
    strcpy(&str1[LEN / 2], "hello");

    rc = strcpyfld_s(&str1[0], LEN, &str1[LEN / 2], 5);
    ERR(ESOVRLP); /* and cleared */
    CHECK_SLACK(str1, LEN);

    /*--------------------------------------------------*/

    strcpy(str1, "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa");
    len = 3;

    strcpy(str2, "bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb");
    slen = 3;
    str2[0] = '\0';

    rc = strcpyfld_s(str1, len, str2, slen);
    ERR(EOK)
    for (j = 0; j < len; j++) {
        if (str1[j] != str2[j]) {
            debug_printf("%s %u  diff s1[%" PRIu32 "]=%d  s2[%" PRIu32 "]=%d   rc=%u \n",
                         __FUNCTION__, __LINE__, j, str1[j], j, str2[j], rc);
            errs++;
        }
    }

    /*--------------------------------------------------*/

    strcpy(str1, "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa");
    len = strlen(str1);

    strcpy(str2, "bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb");
    slen = strlen(str2);
    str2[0] = '\0';

    rc = strcpyfld_s(str1, len, str2, slen);
    ERR(EOK)
    for (j = 0; j < len; j++) {
        if (str1[j] != str2[j]) {
            debug_printf("%s %u  diff s1[%" PRIu32 "]=%d  s2[%" PRIu32 "]=%d   rc=%u \n",
                         __FUNCTION__, __LINE__, j, str1[j], j, str2[j], rc);
            errs++;
        }
    }

    /*--------------------------------------------------*/

    strcpy(str1, "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa");
    len = strlen(str1) + 2;
    str1[20] = '\0';

    strcpy(str2, "bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb");
    slen = strlen(str1);
    str2[0] = '\0';
    str2[20] = '\0';

    rc = strcpyfld_s(str1, len, str2, slen);
    ERR(EOK)
    for (j = 0; j < slen; j++) {
        if (str1[j] != str2[j]) {
            debug_printf("%s %u  diff s1[%" PRIu32 "]=%d  s2[%" PRIu32 "]=%d   rc=%u \n",
                         __FUNCTION__, __LINE__, j, str1[j], j, str2[j], rc);
            errs++;
        }
    }

    /*--------------------------------------------------*/

    /* dmax > RSIZE_MAX_STR with unknown dest size (hidden from the compiler) */
    {
        static volatile size_t hsz = 16;
        char *hp = (char *)malloc(hsz);


        if (!hp) {
            return errs + 1;
        }
        memset(hp, 'x', hsz - 1);
        hp[hsz - 1] = '\0';
        rc = strcpyfld_s(hp, RSIZE_MAX_STR + 1, "a", 1);
        ERR(ESLEMAX)
        free(hp);
    }

    /*--------------------------------------------------*/

    /* dmax > 0x20: the slack of the field is cleared with memset */
    memset(str1, 'x', LEN);
    strcpy(str2, "abc");
    rc = strcpyfld_s(str1, 64, str2, 3);
    ERR(EOK)
    if (memcmp(str1, "abc", 3) != 0) {
        errs++;
    }
    for (j = 3; j < 64; j++) {
        if (str1[j] != '\0') {
            debug_printf("%s %u  slack not cleared at %u\n", __FUNCTION__,
                         __LINE__, (unsigned)j);
            errs++;
            break;
        }
    }
    if (str1[64] != 'x') {
        errs++;
    }

    /*--------------------------------------------------*/

    /* slen > dmax: the whole field is cleared, also behind a null, and
       without reading dest[dmax] */
    {
        char *hp = (char *)malloc(16);

        if (!hp) {
            return errs + 1;
        }
        strcpy(str2, "0123456789abcdefXYZ");
        len = 16;
        slen = 17;
        memcpy(hp, "ab\0SECRET-------", 16);
        rc = strcpyfld_s(hp, len, str2, slen);
        ERR(ESNOSPC);
        CHECK_SLACK(hp, 16);

        memset(hp, 'A', 16);
        rc = strcpyfld_s(hp, len, str2, slen);
        ERR(ESNOSPC);
        CHECK_SLACK(hp, 16);
        free(hp);
    }

    /*--------------------------------------------------*/

    return (errs);
}
