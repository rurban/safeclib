/*------------------------------------------------------------------
 * test_strtok_s
 * File 'str/strtok_s.c'
 * Lines executed:93.55% of 93
 *
 *------------------------------------------------------------------
 */

#include "test_private.h"
#include "safe_str_lib.h"

#ifdef HAVE_STRTOK_S
#define HAVE_NATIVE 1
#else
#define HAVE_NATIVE 0
#endif
#include "test_msvcrt.h"

#if defined(_WIN32) && defined(HAVE_STRTOK_S)
#ifndef MINGW_HAS_SECURE_API
char *strtok_s(char *_Str, const char *_Delim, char **_Context);
#endif
#define strtok_s(dest, dmax, delim, ptr) strtok_s(dest, delim, ptr)
#endif

#define LEN (128)

int main(void) {
    char *p2str;
    char *p2tok;
    char *rc;

    rsize_t len;
    char str1[LEN];
    char str2[LEN];
    int errs = 0;

    /*--------------------------------------------------*/

    print_msvcrt(use_msvcrt);
    strcpy(str1, "aaaaaaaa");
    strcpy(str2, "fedcba");
    len = LEN;

#ifndef HAVE_CT_BOS_OVR
    EXPECT_BOS("empty ptr")
    rc = strtok_s(NULL, &len, str2, NULL);
    init_msvcrt(errno == ESNULLP, &use_msvcrt);
    ERRPTR(NULL);
    /* msvcrt also doesn't reset errno */
    ERRNO_MSVC(ESNULLP, EINVAL);

    EXPECT_BOS("empty dmax")
    rc = strtok_s(str1, NULL, str2, &p2str);
    ERRPTR(NULL);
    ERRNO_MSVC(ESNULLP, 0);
#endif

    /*--------------------------------------------------*/

    len = 0;
    rc = strtok_s(str1, &len, str2, &p2str);
    ERRPTR(NULL);
    ERRNO_MSVC(ESZEROL, 0);

    /*--------------------------------------------------*/

#ifdef HAVE___BUILTIN_OBJECT_SIZE
    /* EXPECT_BOS_TODO("dest overflow") */
    rc = strtok_s(str1, (len = LEN + 1, &len), str2, &p2str);
    ERRPTR(NULL);
    ERRNO_MSVC(EOVERFLOW, 0);
#else
    rc = strtok_s(str1, (len = RSIZE_MAX_STR + 1, &len), str2, &p2str);
    ERRPTR(NULL);
    ERRNO_MSVC(ESLEMAX, 0);
#endif
    /*--------------------------------------------------*/

#ifndef HAVE_CT_BOS_OVR
    len = LEN;
    EXPECT_BOS("empty delim")
    rc = strtok_s(str1, &len, NULL, &p2str);
    ERRPTR(NULL);
    ERRNO_MSVC(ESNULLP, EINVAL);

    len = 0;
    EXPECT_BOS("empty delim")
    rc = strtok_s(str1, &len, NULL, &p2str);
    ERRPTR(NULL);
    ERRNO_MSVC(ESZEROL, EINVAL);

    len = LEN;
    EXPECT_BOS("empty ptr")
    rc = strtok_s(str1, &len, str2, NULL);
    ERRPTR(NULL);
    ERRNO_MSVC(ESNULLP, EINVAL);
#endif

    /*--------------------------------------------------*/

    /* no token test */
    strcpy(str1, "aaaaaaaa");
    len = strlen(str1);

    strcpy(str2, "fedcba");

    p2tok = strtok_s(str1, &len, str2, &p2str);
    if (p2tok != NULL) {
        debug_printf("%s %u token -%s-  remaining -%s- Error \n", __FUNCTION__,
                     __LINE__, p2tok, p2str);
        errs++;
    }
    ERRNO(EOK);

    /*--------------------------------------------------*/

    strcpy(str1, "jklmnopqrst");
    len = strlen(str1) - 2; /* cheat on len */

    strcpy(str2, "fedcba");

    /* the string ends at len, str1[len] is not accessed */
    p2tok = strtok_s(str1, &len, str2, &p2str);
    if (p2tok != str1) {
        debug_printf("%s %u token -%s-  remaining -%s- Error \n", __FUNCTION__,
                     __LINE__, p2tok, p2str);
        errs++;
    }
    ERRNO(EOK);
    if (!use_msvcrt && len != 0) { /* has no dmax arg */
        debug_printf("%s %u  len=%d Error \n", __FUNCTION__, __LINE__,
                     (int)len);
        errs++;
    }

    /*--------------------------------------------------*/

    strcpy(str1, "aaamnopqrst");
    len = strlen(str1);

    strcpy(str2, "fedcba");

    p2tok = strtok_s(str1, &len, str2, &p2str);
    if (p2tok == NULL) {
        debug_printf("%s %u token -%s-  remaining -%s- Error \n", __FUNCTION__,
                     __LINE__, p2tok, p2str);
        errs++;
    }
    ERRNO(EOK);

    /*--------------------------------------------------*/
    /** [1] **/

    strcpy(str1, "aaamnopqrstfedcba");
    len = strlen(str1);

    strcpy(str2, "fedcba");

    p2tok = strtok_s(str1, &len, str2, &p2str);
    if (p2tok == NULL) {
        debug_printf("%s %u token -%s-  remaining -%s- Error \n", __FUNCTION__,
                     __LINE__, p2tok, p2str);
        errs++;
    }
    if (strcmp(p2tok, "mnopqrst")) {
        debug_printf("%s %u token -%s-  remaining -%s- Error \n", __FUNCTION__,
                     __LINE__, p2tok, p2str);
        errs++;
    }
    ERRNO(EOK);
    /* printf("token -%s-  -%s- len=%d \n", p2tok, p2str, (int)len ); */

    /*--------------------------------------------------*/
    /** [2] **/

    p2tok = strtok_s(p2str, &len, str2, &p2str);
    if (p2tok != NULL) {
        debug_printf("%s %u token -%s-  remaining -%s- Error \n", __FUNCTION__,
                     __LINE__, p2tok, p2str);
        errs++;
    }
    ERRNO(EOK);
    /* printf("token -%s-  -%s- len=%d \n", p2tok, p2str, (int)len ); */

    /*--------------------------------------------------*/
    /** [1] **/
    /*debug_printf("test: %u \n", __LINE__);*/

    strcpy(str1, "?a???b,,,#c");
    len = strlen(str1);

    strcpy(str2, "?");

    p2tok = strtok_s(str1, &len, str2, &p2str);
    ERRNO(EOK);

    if (strcmp(p2tok, "a")) {
        debug_printf("%s %u token -%s-  -%s- len=%d error \n", __FUNCTION__,
                     __LINE__, p2tok, p2str, (int)len);
        errs++;
    }
    /* printf("token -%s-  -%s- len=%d \n", p2tok, p2str, (int)len ); */

    /*--------------------------------------------------*/
    /** [2] **/
    strcpy(str1, "?a???b,,,#c");
    len = strlen(str1);

    strcpy(str2, ","); /* change the tokenizer string */

    /** p2tok = strtok_s(p2str, &len, str2, &p2str); **/
    p2tok = strtok_s(NULL, &len, str2, &p2str);
    ERRNO(EOK);

    if (p2tok && strcmp(p2tok, "??b")) {
        debug_printf("%s %u token -%s-  -%s- len=%d error \n", __FUNCTION__,
                     __LINE__, p2tok, p2str, (int)len);
        errs++;
    }
    /* printf("token -%s-  -%s- len=%d \n", p2tok, p2str, (int)len ); */

    /*--------------------------------------------------*/

    strcpy(str1, ",,0,1,23,456,789,a,b,");
    len = strlen(str1);

    strcpy(str2, ","); /* change the tokenizer string */

    xdebug_printf("\n");
    xdebug_printf("String to tokenize str1 = \"%s\"  len = %u\n", str1,
                  (unsigned)len);
    xdebug_printf("String of delimiters str2 = \"%s\" \n", str2);

    p2str = str1;
    p2tok = str1;

    while (p2tok && len) {
        xdebug_printf("  p2tok = strtok_s(p2str, &len, str2, &p2str); \n");

        p2tok = strtok_s(p2str, &len, str2, &p2str);
        ERRNO(EOK);

        xdebug_printf("  token -%s-  -%s- len=%d \n", p2tok, p2str, (int)len);
    }
    /*--------------------------------------------------*/

    strcpy(str1, ",.*;one,two;three,;four*.*.five-six***");

    len = strlen(str1);

    strcpy(str2, ",.;*");

    xdebug_printf("\n");
    xdebug_printf("String to tokenize str1 = \"%s\"  len = %u\n", str1,
                  (unsigned)len);
    xdebug_printf("String of delimiters str2 = \"%s\" \n", str2);

    xdebug_printf("  p2tok = strtok_s(str1, &len, str2, &p2str); \n");
    p2tok = strtok_s(str1, &len, str2, &p2str);
    ERRNO(EOK);
    xdebug_printf("  token -%s-  -%s- len=%d \n", p2tok, p2str, (int)len);

    xdebug_printf("  p2tok = strtok_s(NULL, &len, str2, &p2str); \n");

    p2tok = strtok_s(NULL, &len, str2, &p2str);
    ERRNO(EOK);
    xdebug_printf("  token -%s-  -%s- len=%d \n", p2tok, p2str, (int)len);

    xdebug_printf("  p2tok = strtok_s(NULL, &len, str2, &p2str); \n");

    p2tok = strtok_s(NULL, &len, str2, &p2str);
    xdebug_printf("  token -%s-  -%s- len=%d \n", p2tok, p2str, (int)len);

    xdebug_printf("  p2tok = strtok_s(NULL, &len, str2, &p2str); \n");
    p2tok = strtok_s(NULL, &len, str2, &p2str);
    xdebug_printf("  token -%s-  -%s- len=%d \n", p2tok, p2str, (int)len);

    xdebug_printf("  p2tok = strtok_s(NULL, &len, str2, &p2str); \n");
    p2tok = strtok_s(NULL, &len, str2, &p2str);
    xdebug_printf("  token -%s-  -%s- len=%d \n", p2tok, p2str, (int)len);

    xdebug_printf("  p2tok = strtok_s(NULL, &len, str2, &p2str); \n");
    p2tok = strtok_s(NULL, &len, str2, &p2str);
    xdebug_printf("  token -%s-  -%s- len=%d \n", p2tok, p2str, (int)len);

    /* len is zero at this point */
    xdebug_printf("  p2tok = strtok_s(NULL, &len, str2, &p2str); \n");
    p2tok = strtok_s(NULL, &len, str2, &p2str);
    xdebug_printf("  token -%s-  -%s- len=%d \n", p2tok, p2str, (int)len);

    xdebug_printf("\n");

    /*--------------------------------------------------*/

    strcpy(str1, ",.*;one,two;three,;four*.*.five-six***");

    len = strlen(str1);

    strcpy(str2, ",.;*");

    xdebug_printf("\n");
    xdebug_printf("String to tokenize str1 = \"%s\"  len = %u\n", str1,
                  (unsigned)len);
    xdebug_printf("String of delimiters str2 = \"%s\" \n", str2);

    p2str = str1;
    p2tok = str1;

    while (p2tok && len) {
        xdebug_printf("  p2tok = strtok_s(p2str, &len, str2, &p2str); \n");

        p2tok = strtok_s(p2str, &len, str2, &p2str);
        ERRNO(EOK);

        xdebug_printf("  token -%s-  -%s- len=%d \n", p2tok, p2str, (int)len);
    }
    /*--------------------------------------------------*/

    strcpy(str1, ",.*;one,two;three,;four*.*.five-six***");

    len = strlen(str1) - 1; /** back off the null **/

    strcpy(str2, ",.;*");

    xdebug_printf("\n");
    xdebug_printf("String to tokenize str1 = \"%s\"  len = %u\n", str1,
                  (unsigned)len);
    xdebug_printf("String of delimiters str2 = \"%s\" \n", str2);

    p2str = str1;
    p2tok = str1;

    while (p2tok && len) {
        xdebug_printf("  p2tok = strtok_s(p2str, &len, str2, &p2str); \n");

        p2tok = strtok_s(p2str, &len, str2, &p2str);
        ERRNO(EOK);
        if (p2tok) {
            xdebug_printf("  token -%s-  -%s- len=%d \n", p2tok, p2str,
                          (int)len);
        }
    }
    /*--------------------------------------------------*/

    strcpy(str1, ",.*;one,two;three,;four*.*.five-six***");

    len = strlen(str1) - 15; /** back off a few! **/

    strcpy(str2, ",.;*");

    xdebug_printf("\n");
    xdebug_printf("String to tokenize str1 = \"%s\"  len = %u\n", str1,
                  (unsigned)len);
    xdebug_printf("String of delimiters str2 = \"%s\" \n", str2);

    p2str = str1;
    p2tok = str1;

    while (p2tok && len) {
        xdebug_printf("  p2tok = strtok_s(p2str, &len, str2, &p2str); \n");

        /* p2tok = strtok_s(p2str, &len, str2, &p2str); */
        p2tok = strtok_s(NULL, &len, str2, &p2str);
        ERRNO(EOK);
        if (p2tok) {
            xdebug_printf("  token -%s-  -%s- len=%d \n", p2tok, p2str,
                          (int)len);
        }
    }
    /*--------------------------------------------------*/

    /* the last token extends to the end of the string: the context is
       stored there and the next calls find no more tokens */
    if (!use_msvcrt) {
        strcpy(str1, "one,two");
        len = LEN;
        strcpy(str2, ",");
        p2str = NULL;
        rc = strtok_s(str1, &len, str2, &p2str);
        ERRPTR(str1);
        rc = strtok_s(NULL, &len, str2, &p2str);
        ERRPTR(str1 + 4);
        ERRNO(EOK);
        if (p2str != str1 + 7 || len != LEN - 7) {
            debug_printf("%s %u  context not stored: len=%d\n", __FUNCTION__,
                         __LINE__, (int)len);
            errs++;
        }
        rc = strtok_s(NULL, &len, str2, &p2str);
        ERRPTR(NULL);
        ERRNO(EOK);
        rc = strtok_s(NULL, &len, str2, &p2str);
        ERRPTR(NULL);
        ERRNO(EOK);
        EXPSTR(str1 + 4, "two");

        /* a single token */
        strcpy(str1, "abc");
        len = LEN;
        p2str = NULL;
        rc = strtok_s(str1, &len, str2, &p2str);
        ERRPTR(str1);
        if (p2str != str1 + 3) {
            debug_printf("%s %u  context not stored\n", __FUNCTION__, __LINE__);
            errs++;
        }
        rc = strtok_s(NULL, &len, str2, &p2str);
        ERRPTR(NULL);
        ERRNO(EOK);

        /* no token */
        strcpy(str1, ",,");
        len = LEN;
        p2str = NULL;
        rc = strtok_s(str1, &len, str2, &p2str);
        ERRPTR(NULL);
        ERRNO(EOK);
        if (p2str != str1 + 2) {
            debug_printf("%s %u  context not stored\n", __FUNCTION__, __LINE__);
            errs++;
        }
    }

    /*--------------------------------------------------*/

    /* an empty delim: the whole string is the token */
    if (!use_msvcrt) {
        strcpy(str1, "a,b");
        len = LEN;
        p2str = NULL;
        rc = strtok_s(str1, &len, "", &p2str);
        ERRPTR(str1);
        ERRNO(EOK);
        EXPSTR(str1, "a,b");
        rc = strtok_s(NULL, &len, "", &p2str);
        ERRPTR(NULL);
        ERRNO(EOK);
    }

    /*--------------------------------------------------*/

    /* dest is NULL and the saved context is NULL too */
    p2str = NULL;
    len = LEN;
    strcpy(str2, ",.;*");
    rc = strtok_s(NULL, &len, str2, &p2str);
    ERRPTR(NULL);
    ERRNO_MSVC(ESNULLP, EINVAL);

    /*--------------------------------------------------*/

#ifndef _WIN32
    /* dest is NULL, the context is valid but *dmaxp exceeds RSIZE_MAX_STR */
    strcpy(str1, "aa,bb");
    p2str = str1;
    len = RSIZE_MAX_STR + 1;
    rc = strtok_s(NULL, &len, str2, &p2str);
    ERRPTR(NULL);
    ERRNO(ESLEMAX);

    /*--------------------------------------------------*/

    /* unterminated delim: longer than STRTOK_DELIM_MAX_LEN chars */
    {
        char delim[STRTOK_DELIM_MAX_LEN + 8];
        memset(delim, 'x', sizeof(delim) - 1);
        delim[sizeof(delim) - 1] = '\0';

        strcpy(str1, "abc,def");
        len = strlen(str1);
        p2str = str1;
        rc = strtok_s(str1, &len, delim, &p2str);
        ERRPTR(NULL);
        ERRNO(ESUNTERM);
        if (p2str != NULL || len != 0) {
            debug_printf("%s %u  context not reset: len=%d\n", __FUNCTION__,
                         __LINE__, (int)len);
            errs++;
        }
        EXPSTR(str1, ""); /* first char nulled */
    }

    /*--------------------------------------------------*/

    /* unterminated dest of unknown size: the string ends at dmax,
       dest[dmax] is not accessed */
    {
        static volatile size_t hsz = 4;
        char *hp = (char *)malloc(hsz);

        if (!hp) {
            return errs + 1;
        }
        memcpy(hp, "abcd", 4);
        len = 4;
        rc = strtok_s(hp, &len, ",", &p2str);
        ERRPTR(hp);
        ERRNO(EOK);
        if (len != 0 || memcmp(hp, "abcd", 4)) {
            debug_printf("%s %u  len=%d Error\n", __FUNCTION__, __LINE__,
                         (int)len);
            errs++;
        }

        memcpy(hp, "ab,d", 4);
        len = 4;
        rc = strtok_s(hp, &len, ",", &p2str);
        ERRPTR(hp);
        ERRNO(EOK);
        rc = strtok_s(NULL, &len, ",", &p2str);
        ERRPTR(hp + 3);
        ERRNO(EOK);
        if (len != 0 || memcmp(hp, "ab\0d", 4)) {
            debug_printf("%s %u  len=%d Error\n", __FUNCTION__, __LINE__,
                         (int)len);
            errs++;
        }

        /* only delimiters */
        memcpy(hp, ",,,,", 4);
        len = 4;
        rc = strtok_s(hp, &len, ",", &p2str);
        ERRPTR(NULL);
        ERRNO(EOK);
        if (len != 0 || memcmp(hp, ",,,,", 4)) {
            debug_printf("%s %u  len=%d Error\n", __FUNCTION__, __LINE__,
                         (int)len);
            errs++;
        }
        free(hp);
    }

#ifdef HAVE___BUILTIN_OBJECT_SIZE
    /* unterminated dest of known size */
    {
        char unterm[4];

        memcpy(unterm, "abcd", 4);
        len = 4;
        p2str = unterm;
        rc = strtok_s(unterm, &len, ",", &p2str);
        ERRPTR(NULL);
        ERRNO(ESUNTERM);
        if (p2str != NULL || len != 0 || memcmp(unterm, "abcd", 4)) {
            debug_printf("%s %u  context not reset: len=%d\n", __FUNCTION__,
                         __LINE__, (int)len);
            errs++;
        }

        memcpy(unterm, ",,,,", 4);
        len = 4;
        p2str = unterm;
        rc = strtok_s(unterm, &len, ",", &p2str);
        ERRPTR(NULL);
        ERRNO(ESUNTERM);
        if (p2str != NULL || len != 0) {
            debug_printf("%s %u  context not reset: len=%d\n", __FUNCTION__,
                         __LINE__, (int)len);
            errs++;
        }
    }
#endif
#endif

    /*--------------------------------------------------*/

    return (errs);
}
