/*------------------------------------------------------------------
 * test_strfirstsame_s
 * File 'extstr/strfirstsame_s.c'
 * Lines executed:100.00% of 22
 *
 *------------------------------------------------------------------
 */

#include "test_private.h"
#include "safe_str_lib.h"

#define LEN (128)
#define SHORT_LEN (5)

int main(void) {
    errno_t rc;
    rsize_t ind;

    char str1[LEN];
    char str2[LEN];
    int errs = 0;

    /*--------------------------------------------------*/

#ifndef HAVE_CT_BOS_OVR
    EXPECT_BOS("empty dest")
    rc = strfirstsame_s(NULL, LEN, str2, &ind);
    ERR(ESNULLP)
    if (ind != 0) {
        debug_printf("%s %u  Error  ind=%d rc=%d \n", __FUNCTION__, __LINE__,
                     (int)ind, rc);
        errs++;
    }
    /*--------------------------------------------------*/

    EXPECT_BOS("empty src")
    rc = strfirstsame_s(str1, LEN, NULL, &ind);
    ERR(ESNULLP)
    if (ind != 0) {
        debug_printf("%s %u  Error  ind=%d rc=%d \n", __FUNCTION__, __LINE__,
                     (int)ind, rc);
        errs++;
    }
    /*--------------------------------------------------*/

    EXPECT_BOS("empty resultp")
    rc = strfirstsame_s(str1, LEN, str2, NULL);
    ERR(ESNULLP)
    /*--------------------------------------------------*/

    EXPECT_BOS("empty dest or dmax")
    rc = strfirstsame_s(str1, 0, str2, &ind);
    ERR(ESZEROL)
    if (ind != 0) {
        debug_printf("%s %u  Error  ind=%d rc=%d \n", __FUNCTION__, __LINE__,
                     (int)ind, rc);
        errs++;
    }
    /*--------------------------------------------------*/

    EXPECT_BOS("dest overflow")
    rc = strfirstsame_s(str1, RSIZE_MAX_STR + 1, str2, &ind);
    ERR(ESLEMAX)
    if (ind != 0) {
        debug_printf("%s %u  Error  ind=%d rc=%d \n", __FUNCTION__, __LINE__,
                     (int)ind, rc);
        errs++;
    }
#endif
    /*--------------------------------------------------*/

    str1[0] = '\0';
    str2[0] = '\0';

    rc = strfirstsame_s(str1, LEN, str2, &ind);
    ERR(ESNOTFND)
    if (ind != 0) {
        debug_printf("%s %u  Error  ind=%d rc=%d \n", __FUNCTION__, __LINE__,
                     (int)ind, rc);
        errs++;
    }
    /*--------------------------------------------------*/

    strcpy(str1, "kEEP it simple");
    strcpy(str2, "keep it simple");

    rc = strfirstsame_s(str1, LEN, str2, &ind);
    ERR(EOK)
    if (ind != 0) {
        debug_printf("%s %u  Error ind=%d  rc=%d \n", __FUNCTION__, __LINE__,
                     (int)ind, rc);
        errs++;
    }
    /*--------------------------------------------------*/

    strcpy(str1, "Keep it simple");
    strcpy(str2, "keep it simple");

    rc = strfirstsame_s(str1, LEN, str2, &ind);
    ERR(EOK)
    if (ind != 1) {
        debug_printf("%s %u  Error ind=%d  rc=%d \n", __FUNCTION__, __LINE__,
                     (int)ind, rc);
        errs++;
    }
    /*--------------------------------------------------*/

    strcpy(str1, "KEEP it simple");
    strcpy(str2, "keep it simple");

    rc = strfirstsame_s(str1, LEN, str2, &ind);
    ERR(EOK)
    if (ind != 4) {
        debug_printf("%s %u  Error ind=%d  rc=%d \n", __FUNCTION__, __LINE__,
                     (int)ind, rc);
        errs++;
    }
    /*--------------------------------------------------*/

    strcpy(str1, "keep it simple");
    strcpy(str2, "KEEP_IT_SIMPLe");

    rc = strfirstsame_s(str1, 13, str2, &ind);
    ERR(ESNOTFND)
    if (ind != 0) {
        debug_printf("%s %u  Error ind=%d  rc=%d \n", __FUNCTION__, __LINE__,
                     (int)ind, rc);
        errs++;
    }
    /*--------------------------------------------------*/

    strcpy(str1, "keep it simple");
    strcpy(str2, "KEEP_IT_SIMPLe");

    rc = strfirstsame_s(str1, 14, str2, &ind);
    ERR(EOK)
    if (ind != 13) {
        debug_printf("%s %u  Error ind=%d  rc=%d \n", __FUNCTION__, __LINE__,
                     (int)ind, rc);
        errs++;
    }
    /*--------------------------------------------------*/

    strcpy(str1, "keep it simple");

    /* same string for src and dest */
    rc = strfirstsame_s(str1, LEN, str1, &ind);
    if (rc != EOK) {
        debug_printf("%s %u  Error ind=%d  rc=%d \n", __FUNCTION__, __LINE__,
                     (int)ind, rc);
        errs++;
    }
    if (ind != 0) {
        debug_printf("%s %u  Error ind=%d  rc=%d \n", __FUNCTION__, __LINE__,
                     (int)ind, rc);
        errs++;
    }
    /*--------------------------------------------------*/

    strcpy(str1, "KEEP it simple");
    strcpy(str2, "keep it simple");

    rc = strfirstsame_s(str1, 1, str2, &ind);
    if (rc != ESNOTFND) {
        debug_printf("%s %u  Error ind=%d  rc=%d \n", __FUNCTION__, __LINE__,
                     (int)ind, rc);
        errs++;
    }
    if (ind != 0) {
        debug_printf("%s %u  Error ind=%d  rc=%d \n", __FUNCTION__, __LINE__,
                     (int)ind, rc);
        errs++;
    }
    /*--------------------------------------------------*/

    strcpy(str1, "keep it simple");
    strcpy(str2, "KEEP_IT_SIMPLE");

    rc = strfirstsame_s(str1, 5, str2, &ind);
    if (rc != ESNOTFND) {
        debug_printf("%s %u  Error ind=%d  rc=%d \n", __FUNCTION__, __LINE__,
                     (int)ind, rc);
        errs++;
    }
    if (ind != 0) {
        debug_printf("%s %u  Error ind=%d  rc=%d \n", __FUNCTION__, __LINE__,
                     (int)ind, rc);
        errs++;
    }
    /*--------------------------------------------------*/

    strcpy(str1, "keep it simple");
    strcpy(str2, "KEEP_IT_SIMPLE");

    rc = strfirstsame_s(str1, LEN, str2, &ind);
    if (rc != ESNOTFND) {
        debug_printf("%s %u  Error ind=%d  rc=%d \n", __FUNCTION__, __LINE__,
                     (int)ind, rc);
        errs++;
    }
    if (ind != 0) {
        debug_printf("%s %u  Error ind=%d  rc=%d \n", __FUNCTION__, __LINE__,
                     (int)ind, rc);
        errs++;
    }
    /*--------------------------------------------------*/

    /* dmax > RSIZE_MAX_STR with unknown dest size (hidden from the compiler) */
    {
        static volatile size_t hsz = 16;
        char *hp = (char *)malloc(hsz);
        rsize_t r;

        if (!hp) {
            return errs + 1;
        }
        memset(hp, 'x', hsz - 1);
        hp[hsz - 1] = '\0';
        rc = strfirstsame_s(hp, RSIZE_MAX_STR + 1, "a", &r);
        ERR(ESLEMAX)
        free(hp);
    }

    /*--------------------------------------------------*/

    /* exact-size buffer without null: no read at dest[dmax] */
    {
        char *hp = (char *)malloc(4);

        if (!hp) {
            return errs + 1;
        }
        memcpy(hp, "abcd", 4);
        rc = strfirstsame_s(hp, 4, "xxxxx", &ind);
        ERR(ESNOTFND)
        free(hp);
    }

    /*--------------------------------------------------*/

    return (errs);
}
