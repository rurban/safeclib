/*------------------------------------------------------------------
 * test_wcstok_s
 * File 'wchar/wcstok_s.c'
 * Lines executed:93.68% of 95
 *
 *------------------------------------------------------------------
 */

#include "test_private.h"
#include "safe_str_lib.h"

#ifdef HAVE_WCSTOK_S
#define HAVE_NATIVE 1
#else
#define HAVE_NATIVE 0
#endif
#include "test_msvcrt.h"

#if defined(_WIN32) && defined(HAVE_WCSTOK_S)
#ifndef MINGW_HAS_SECURE_API
wchar_t *wcstok_s(wchar_t *_Str, const wchar_t *_Delim, wchar_t **_Context);
#endif
#define wcstok_s(dest, dmax, delim, ptr) wcstok_s(dest, delim, ptr)
#endif

#define LEN (128)

int main(void) {
    wchar_t *p2str = NULL;
    wchar_t *p2tok;
    wchar_t *rc;

    rsize_t len;
    wchar_t str1[LEN];
    wchar_t str2[LEN];
    int errs = 0;

    /*--------------------------------------------------*/
    print_msvcrt(use_msvcrt);
    wcscpy(str1, L"aaaaaaaa");
    wcscpy(str2, L"fedcba");
    len = LEN;

    rc = wcstok_s(NULL, &len, str2, &p2str);
    init_msvcrt(errno == ESNULLP, &use_msvcrt);
    ERRPTR(NULL);
    /* msvcrt also doesn't reset errno */
    ERRNO_MSVC(ESNULLP, EINVAL);

#ifndef HAVE_CT_BOS_OVR
    EXPECT_BOS("empty dmax")
    rc = wcstok_s(str1, NULL, str2, &p2str);
    ERRPTR(NULL);
    ERRNO_MSVC(ESNULLP, 0);
#endif

    /*--------------------------------------------------*/

    /* EXPECT_BOS("empty dmax") */
    rc = wcstok_s(str1, (len = 0, &len), str2, &p2str);
    ERRPTR(NULL);
    ERRNO_MSVC(ESZEROL, 0);

    /*--------------------------------------------------*/

    /* EXPECT_BOS("buf overflow") */
    rc = wcstok_s(str1, (len = RSIZE_MAX_WSTR + 1, &len), str2, &p2str);
    ERRPTR(NULL);
    ERRNO_MSVC(ESLEMAX, 0);

    /*--------------------------------------------------*/

#ifndef HAVE_CT_BOS_OVR
    len = LEN;
    EXPECT_BOS("empty delim")
    rc = wcstok_s(str1, &len, NULL, &p2str);
    ERRPTR(NULL);
    ERRNO_MSVC(ESNULLP, EINVAL);

    len = 0;
    EXPECT_BOS("empty delim")
    rc = wcstok_s(str1, &len, NULL, &p2str);
    ERRPTR(NULL);
    ERRNO_MSVC(ESZEROL, EINVAL);

    len = LEN;
    EXPECT_BOS("empty ptr")
    rc = wcstok_s(str1, &len, str2, NULL);
    ERRPTR(NULL);
    ERRNO_MSVC(ESNULLP, EINVAL);
#endif

    /*--------------------------------------------------*/

    /* no token test */
    wcscpy(str1, L"aaaaaaaa");
    len = wcslen(str1);

    wcscpy(str2, L"fedcba");

    p2tok = wcstok_s(str1, &len, str2, &p2str);
    if (p2tok) {
        debug_printf("%s %u token -%ls-  remaining -%ls- Error \n",
                     __FUNCTION__, __LINE__, p2tok, p2str);
        errs++;
    }
    ERRNO(EOK);

    /*--------------------------------------------------*/

    wcscpy(str1, L"jklmnopqrst");
    len = wcslen(str1) - 2; /* cheat on len */

    wcscpy(str2, L"fedcba");

    /* dest ends after len chars, str1[len] is not accessed */
    p2tok = wcstok_s(str1, &len, str2, &p2str);
    if (p2tok != str1 || (!use_msvcrt && len != 0) ||
        wcscmp(str1, L"jklmnopqrst")) {
        debug_printf("%s %u token -%ls-  remaining -%ls- len=%d Error \n",
                     __FUNCTION__, __LINE__, p2tok, p2str, (int)len);
        errs++;
    }
    ERRNO(EOK);

    /*--------------------------------------------------*/

    wcscpy(str1, L"aaamnopqrst");
    len = wcslen(str1);

    wcscpy(str2, L"fedcba");

    p2tok = wcstok_s(str1, &len, str2, &p2str);
    if (!p2tok) {
        debug_printf("%s %u token -%ls-  remaining -%ls- Error \n",
                     __FUNCTION__, __LINE__, p2tok, p2str);
        errs++;
    }
    ERRNO(EOK);

    /*--------------------------------------------------*/
    /** [1] **/

    wcscpy(str1, L"aaamnopqrstfedcba");
    len = wcslen(str1);

    wcscpy(str2, L"fedcba");

    p2tok = wcstok_s(str1, &len, str2, &p2str);
    if (!p2tok) {
        debug_printf("%s %u token -null-  remaining -%ls- Error \n",
                     __FUNCTION__, __LINE__, p2str);
        errs++;
    } else if (wcscmp(p2tok, L"mnopqrst")) {
        debug_printf("%s %u token -%ls-  remaining -%ls- Error \n",
                     __FUNCTION__, __LINE__, p2tok, p2str);
        errs++;
    }
    /* printf("token -%ls-  -%ls- len=%d \n", p2tok, p2str, (int)len ); */
    ERRNO(EOK);

    /*--------------------------------------------------*/
    /** [2] **/

    p2tok = wcstok_s(p2str, &len, str2, &p2str);
    if (p2tok) {
        debug_printf("%s %u token -%ls-  remaining -%ls- Error \n",
                     __FUNCTION__, __LINE__, p2tok, p2str);
        errs++;
    }
    ERRNO(EOK);
    /* printf("token -%ls-  -%ls- len=%d \n", p2tok, p2str, (int)len ); */

    /*--------------------------------------------------*/
    /** [1] **/

    wcscpy(str1, L"?a???b,,,#c");
    len = wcslen(str1);

    wcscpy(str2, L"?");

    p2tok = wcstok_s(str1, &len, str2, &p2str);
    ERRNO(EOK);

    if (wcscmp(p2tok, L"a")) {
        debug_printf("%s %u token -%ls-  -%ls- len=%d Error \n", __FUNCTION__,
                     __LINE__, p2tok, p2str, (int)len);
        errs++;
    }
    /* printf("token -%ls-  -%ls- len=%d \n", p2tok, p2str, (int)len ); */

    /*--------------------------------------------------*/
    /** [2] **/
    wcscpy(str1, L"?a???b,,,#c");
    len = wcslen(str1);

    wcscpy(str2, L","); /* change the tokenizer string */

    /** p2tok = wcstok_s(p2str, &len, str2, &p2str); **/
    p2tok = wcstok_s(NULL, &len, str2, &p2str);
    ERRNO(EOK);

    if (wcscmp(p2tok, L"??b")) {
        debug_printf("%s %u token -%ls-  -%ls- len=%d Error \n", __FUNCTION__,
                     __LINE__, p2tok, p2str, (int)len);
        errs++;
    }
    /* printf("token -%ls-  -%ls- len=%d \n", p2tok, p2str, (int)len ); */

    /*--------------------------------------------------*/

    wcscpy(str1, L",,0,1,23,456,789,a,b,");
    len = wcslen(str1);

    wcscpy(str2, L","); /* change the tokenizer string */

    xdebug_printf("String to tokenize str1 = \"%ls\"  len = %u\n", str1,
                  (unsigned)len);
    xdebug_printf("String of delimiters str2 = \"%ls\" \n", str2);

    p2str = str1;
    p2tok = str1;

    while (p2tok && len) {

        xdebug_printf("%u  p2tok = wcstok_s(p2str, &len, str2, &p2str); \n",
                      __LINE__);
        p2tok = wcstok_s(p2str, &len, str2, &p2str);
        if (p2tok) {
            xdebug_printf("%u  token -%ls-  -%ls- len=%d \n", __LINE__, p2tok,
                          p2str, (int)len);
        }
        ERRNO(EOK);
    }
    /*--------------------------------------------------*/

    wcscpy(str1, L",.*;one,two;three,;four*.*.five-six***");

    len = wcslen(str1);

    wcscpy(str2, L",.;*");

    xdebug_printf("String to tokenize str1 = \"%ls\"  len = %u\n", str1,
                  (unsigned)len);
    xdebug_printf("String of delimiters str2 = \"%ls\" \n", str2);

    xdebug_printf("%u  p2tok = wcstok_s(str1, &len, str2, &p2str); \n",
                  __LINE__);
    p2tok = wcstok_s(str1, &len, str2, &p2str);
    xdebug_printf("  token -%ls-  -%ls- len=%d \n", p2tok, p2str, (int)len);

    xdebug_printf("%u  p2tok = wcstok_s(NULL, &len, str2, &p2str); \n",
                  __LINE__);
    p2tok = wcstok_s(NULL, &len, str2, &p2str);
    xdebug_printf("  token -%ls-  -%ls- len=%d \n", p2tok, p2str, (int)len);

    xdebug_printf("%u  p2tok = wcstok_s(NULL, &len, str2, &p2str); \n",
                  __LINE__);
    p2tok = wcstok_s(NULL, &len, str2, &p2str);
    xdebug_printf("  token -%ls-  -%ls- len=%d \n", p2tok, p2str, (int)len);

    xdebug_printf("%u  p2tok = wcstok_s(NULL, &len, str2, &p2str); \n",
                  __LINE__);
    p2tok = wcstok_s(NULL, &len, str2, &p2str);
    xdebug_printf("  token -%ls-  -%ls- len=%d \n", p2tok, p2str, (int)len);

    xdebug_printf("%u  p2tok = wcstok_s(NULL, &len, str2, &p2str); \n",
                  __LINE__);
    p2tok = wcstok_s(NULL, &len, str2, &p2str);
    xdebug_printf("  token -%ls-  -%ls- len=%d \n", p2tok, p2str, (int)len);

    /*xdebug_printf("%u  p2tok = wcstok_s(NULL, &len, str2, &p2str); \n",
    __LINE__); p2tok = wcstok_s(NULL, &len, str2, &p2str);
    xdebug_printf("  token -%ls-  -%ls- len=%d \n", p2tok, p2str, (int)len );*/

    /* len is zero at this point */
    xdebug_printf("%u  p2tok = wcstok_s(NULL, &len, str2, &p2str); \n",
                  __LINE__);
    p2tok = wcstok_s(NULL, &len, str2, &p2str);
    if (p2tok) {
        xdebug_printf("%u  token -%ls-  -%ls- len=%d \n", __LINE__, p2tok,
                      p2str, (int)len);
    }

    ERRNO(EOK);
    xdebug_printf("\n");

    /*--------------------------------------------------*/

    wcscpy(str1, L",.*;one,two;three,;four*.*.five-six***");

    len = wcslen(str1);

    wcscpy(str2, L",.;*");

    xdebug_printf("String to tokenize str1 = \"%ls\"  len = %u\n", str1,
                  (unsigned)len);
    xdebug_printf("String of delimiters str2 = \"%ls\" \n", str2);

    p2str = str1;
    p2tok = str1;

    while (p2tok && len) {
        xdebug_printf("  p2tok = wcstok_s(p2str, &len, str2, &p2str); \n");
        p2tok = wcstok_s(p2str, &len, str2, &p2str);
        ERRNO(EOK);
        if (p2tok) {
            xdebug_printf("%u  token -%ls-  -%ls- len=%d \n", __LINE__, p2tok,
                          p2str, (int)len);
        }
    }
    /*--------------------------------------------------*/

    wcscpy(str1, L",.*;one,two;three,;four*.*.five-six***");

    len = wcslen(str1) - 1; /** back off the null **/

    wcscpy(str2, L",.;*");

    xdebug_printf("String to tokenize str1 = \"%ls\"  len = %u\n", str1,
                  (unsigned)len);
    xdebug_printf("String of delimiters str2 = \"%ls\" \n", str2);

    p2str = str1;
    p2tok = str1;

    while (p2tok && len) {
        xdebug_printf("  p2tok = wcstok_s(p2str, &len, str2, &p2str); \n");
        p2tok = wcstok_s(p2str, &len, str2, &p2str);
        ERRNO(EOK);
        if (p2tok) {
            xdebug_printf("%u  token -%ls-  -%ls- len=%d \n", __LINE__, p2tok,
                          p2str, (int)len);
        }
    }
    /*--------------------------------------------------*/

    wcscpy(str1, L",.*;one,two;three,;four*.*.five-six***");

    len = wcslen(str1) - 15; /** back off a few! **/

    wcscpy(str2, L",.;*");

    xdebug_printf("String to tokenize str1 = \"%ls\"  len = %u\n", str1,
                  (unsigned)len);
    xdebug_printf("String of delimiters str2 = \"%ls\" \n", str2);

    p2str = str1;
    p2tok = str1;

    while (p2tok && len) {
        xdebug_printf("  p2tok = wcstok_s(p2str, &len, str2, &p2str); \n");
        /* p2tok = wcstok_s(p2str, &len, str2, &p2str); */
        p2tok = wcstok_s(NULL, &len, str2, &p2str);
        ERRNO(EOK);
        if (p2tok) {
            xdebug_printf("%u  token -%ls-  -%ls- len=%d \n", __LINE__, p2tok,
                          p2str, (int)len);
        }
    }
    /*--------------------------------------------------*/

    /* *dmaxp exceeds the compile-time known dest size */
#if !defined(HAVE_CT_BOS_OVR) && defined(HAVE___BUILTIN_OBJECT_SIZE)
    wcscpy(str1, L"one,two");
    wcscpy(str2, L",");
    p2str = NULL;
    len = LEN + 10;
    rc = wcstok_s(str1, &len, str2, &p2str);
    if (!use_msvcrt) {
        ERRPTR(NULL);
    }
    ERRNO_MSVC(EOVERFLOW, 0);
#endif

    /* delim unterminated within STRTOK_DELIM_MAX_LEN */
    wcscpy(str1, L"abc");
    wmemset(str2, L'z', STRTOK_DELIM_MAX_LEN + 4);
    str2[STRTOK_DELIM_MAX_LEN + 4] = L'\0';
    p2str = NULL;
    len = wcslen(str1);
    rc = wcstok_s(str1, &len, str2, &p2str);
    if (!use_msvcrt) {
        ERRPTR(NULL);
    }
    ERRNO_MSVC(ESUNTERM, 0);

    /* unterminated dest: dest[len] is neither read nor written */
    if (!use_msvcrt) {
        static volatile size_t hsz = 4;
        wchar_t *hp = (wchar_t *)malloc(hsz * sizeof(wchar_t));
        if (!hp)
            return errs + 1;
        wcscpy(str2, L",");
        wmemcpy(hp, L"abcd", 4);
        p2str = NULL;
        len = 4;
        p2tok = wcstok_s(hp, &len, str2, &p2str);
        if (p2tok != hp || len != 0 || wmemcmp(hp, L"abcd", 4)) {
            debug_printf("%s %u token %p len=%d Error \n", __FUNCTION__,
                         __LINE__, (void *)p2tok, (int)len);
            errs++;
        }
        ERRNO(EOK);

        wmemcpy(hp, L",,,,", 4);
        p2str = NULL;
        len = 4;
        p2tok = wcstok_s(hp, &len, str2, &p2str);
        if (p2tok || len != 0 || wmemcmp(hp, L",,,,", 4)) {
            debug_printf("%s %u token %p len=%d Error \n", __FUNCTION__,
                         __LINE__, (void *)p2tok, (int)len);
            errs++;
        }
        ERRNO(EOK);
        free(hp);
    }

#ifdef HAVE___BUILTIN_OBJECT_SIZE
    /* but with len being the known size of dest it is unterminated */
    if (!use_msvcrt) {
        wchar_t un[4];
        wmemcpy(un, L"abcd", 4);
        wcscpy(str2, L",");
        p2str = un;
        len = 4;
        rc = wcstok_s(un, &len, str2, &p2str);
        ERRPTR(NULL);
        ERRNO(ESUNTERM);
        if (p2str || len != 0 || wmemcmp(un, L"abcd", 4)) {
            debug_printf("%s %u remaining %p len=%d Error \n", __FUNCTION__,
                         __LINE__, (void *)p2str, (int)len);
            errs++;
        }
    }
#endif

    /* the last token extends to the end of dest: the context is still
       stored, subsequent calls return NULL */
    wcscpy(str1, L"a,bcdefgh");
    wcscpy(str2, L",");
    p2str = NULL;
    len = 10;
    p2tok = wcstok_s(str1, &len, str2, &p2str);
    ERRNO(EOK);
    p2tok = wcstok_s(NULL, &len, str2, &p2str);
    ERRNO(EOK);
    if (p2tok != &str1[2] || (!use_msvcrt && len != 1) ||
        p2str != &str1[9]) {
        debug_printf("%s %u token -%ls-  remaining %p len=%d Error \n",
                     __FUNCTION__, __LINE__, p2tok, (void *)p2str, (int)len);
        errs++;
    }
    rc = wcstok_s(NULL, &len, str2, &p2str);
    ERRPTR(NULL);
    ERRNO(EOK);
    if (wcscmp(&str1[2], L"bcdefgh") || p2str != &str1[9]) {
        debug_printf("%s %u token -%ls-  remaining %p Error \n", __FUNCTION__,
                     __LINE__, &str1[2], (void *)p2str);
        errs++;
    }

    /* single token: the context is stored by the first call */
    wcscpy(str1, L"hello");
    p2str = str2;
    len = 6;
    p2tok = wcstok_s(str1, &len, str2, &p2str);
    ERRNO(EOK);
    if (p2tok != str1 || p2str != &str1[5]) {
        debug_printf("%s %u token -%ls-  remaining %p Error \n", __FUNCTION__,
                     __LINE__, p2tok, (void *)p2str);
        errs++;
    }
    rc = wcstok_s(NULL, &len, str2, &p2str);
    ERRPTR(NULL);
    ERRNO(EOK);

    /* no delimiters: the rest of dest is the token */
    wcscpy(str1, L"a,b");
    str2[0] = L'\0';
    p2str = NULL;
    len = 4;
    p2tok = wcstok_s(str1, &len, str2, &p2str);
    ERRNO(EOK);
    if (p2tok != str1 || wcscmp(str1, L"a,b")) {
        debug_printf("%s %u token %p Error \n", __FUNCTION__, __LINE__,
                     (void *)p2tok);
        errs++;
    }
    rc = wcstok_s(NULL, &len, str2, &p2str);
    ERRPTR(NULL);
    ERRNO(EOK);

    /*--------------------------------------------------*/

    return (errs);
}
