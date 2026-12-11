/*------------------------------------------------------------------
 * test_mbstowcs_s
 * File 'wchar/mbstowcs_s.c'
 * Lines executed:100.00% of 39
 * locale specific, sets it to C and UTF-8
 *
 *------------------------------------------------------------------
 */

#include "test_private.h"
#include "safe_str_lib.h"

#ifdef HAVE_MBSTOWCS_S
#define HAVE_NATIVE 1
#else
#define HAVE_NATIVE 0
#endif
#include "test_msvcrt.h"

#define LEN (128)

static wchar_t dest[LEN];
static char src[LEN];

#ifdef HAVE_WCHAR_H
#include <stdlib.h>
#include <locale.h>
#ifdef HAVE_LANGINFO_H
#include <langinfo.h>
#endif

int test_mbstowcs_s(void);

int test_mbstowcs_s(void) {
    errno_t rc;
    size_t ind;
    const char *cs;
    const char *lang;
    const char *lc_cat;
    int errs = 0;

    /*--------------------------------------------------*/

    cs = "a";
    strcpy(src, "abc");
    print_msvcrt(use_msvcrt);
#ifndef HAVE_CT_BOS_OVR
    EXPECT_BOS("empty retvalp") EXPECT_BOS("empty src or len")
    rc = mbstowcs_s(NULL, NULL, LEN, cs, 0);
    init_msvcrt(rc == ESNULLP, &use_msvcrt);
    ERR_MSVC(ESNULLP, EINVAL);

    EXPECT_BOS("empty src") EXPECT_BOS("empty src or len")
    rc = mbstowcs_s(&ind, dest, LEN, NULL, 0);
    ERR_MSVC(ESNULLP, EINVAL);

    src[0] = '\0';
    EXPECT_BOS("empty src or len")
    rc = mbstowcs_s(&ind, NULL, 0, cs, 0);
#ifdef BSD_LIKE
    if (rc != 2) { /* BSD's return 2 */
        printf("%s %u wrong mbstowcs(NULL,\"\\0\"): %d\n", __FUNCTION__,
               __LINE__, (int)rc);
    }
#else
    ERR(0);
#endif

    EXPECT_BOS("empty dmax")
    rc = mbstowcs_s(&ind, dest, 0, cs, 3);
    ERR_MSVC(ESZEROL, EINVAL);

    EXPECT_BOS("dest overflow")
    rc = mbstowcs_s(&ind, dest, RSIZE_MAX_STR + 1, cs, 3);
    ERR_MSVC(ESLEMAX, 0);

#ifdef HAVE___BUILTIN_OBJECT_SIZE
    EXPECT_BOS("dest overflow")
    rc = mbstowcs_s(&ind, dest, LEN + 1, cs, 3);
    ERR(EOVERFLOW);
#endif

    dest[0] = L'a';
    GCC_PUSH_WARN_RESTRICT
    EXPECT_BOS("dest overlap")
    rc = mbstowcs_s(&ind, dest, LEN, (const char *)dest, 1);
    GCC_POP_WARN_RESTRICT
    ERR_MSVC(ESOVRLP, ERANGE);

    {
        void *p1;
        cs = "abcdef";
        GCC_PUSH_WARN_RESTRICT
        EXPECT_BOS("dest overlap")
        rc = mbstowcs_s(&ind, (wchar_t *)&p1, 1, (const char *)&p1, 1);
        GCC_POP_WARN_RESTRICT
        ERR_MSVC(ESOVRLP, ERANGE);
    }
#endif

    /*--------------------------------------------------*/

    rc = mbstowcs_s(&ind, dest, LEN, (cs = "abcdef", cs), 3);
    ERR(EOK);
    INDCMP(!= 3);
    WCHECK_SLACK(&dest[3], LEN - 3);

    rc = mbstowcs_s(&ind, dest, LEN, (cs = "abcdef", cs), 8);
    ERR(EOK);
    INDCMP(!= 6);
    WCHECK_SLACK(&dest[6], LEN - 6);

    rc = mbstowcs_s(&ind, NULL, LEN, (cs = "abcdef", cs), 2);
    ERR(EOK);
    INDCMP(!= 6);

    SETLOCALE_C;
    SETLANG("C");
    CHKLOCALE_C;

    rc = mbstowcs_s(&ind, dest, LEN, (cs = "\x7f", cs), 1);
    ERR(EOK);
    INDCMP(!= 1);

    SETLOCALE_UTF8;
    SETLANG("default");
    REQLOCALE("UTF-8")

    rc = mbstowcs_s(&ind, dest, LEN,
                    (cs = "\xe2\x86\x92"
                          "abc",
                     cs),
                    32);
    {
        /* TODO: EILSEQ with cygwin64 */
#if defined(HAVE_CYGWIN64)
        int saveerrs = errs;
        const char *todo = "Todo";
#else
        const char *todo = "Error";
#endif
        if (rc != EOK) {
            debug_printf("%s %u  %s rc=%d ind=%d\n", __FUNCTION__, __LINE__,
                         todo, (int)rc, (int)ind);
            errs++;
        }
        if (ind != 4) {
            printf("%s %u  %s  ind=%d rc=%d \n", __FUNCTION__, __LINE__, todo,
                   (int)ind, rc);
            errs++;
        }
        /* WCHECK_SLACK(&dest[4], LEN-4); */
        if (dest[0] != 0x2192) {
            printf("%s %u  %s  ind=%d rc=%d %ld 0x%lx\n", __FUNCTION__,
                   __LINE__, todo, (int)ind, rc, (long)dest[0], (long)dest[0]);
            errs++;
        }
        if (dest[1] != 'a') {
            printf("%s %u  %s  ind=%d rc=%d 0x%lx\n", __FUNCTION__, __LINE__,
                   todo, (int)ind, rc, (long)dest[1]);
            errs++;
        }
#if defined(HAVE_CYGWIN64)
        if (errs)
            printf("TODO cygwin64 EILSEQ of \"\\xe2\\x86\\x92\"\n");
        errs = saveerrs;
#endif
    }

    /* len > dmax must not write past dmax. Hide the size from the compiler. */
    if (!use_msvcrt) {
        static volatile size_t hsz = 8 + 32;
        wchar_t *hp = (wchar_t *)malloc(hsz * sizeof(wchar_t));
        size_t i;

        if (!hp) {
            return errs + 1;
        }
        for (i = 0; i < hsz; i++) {
            hp[i] = L'x';
        }
        rc = mbstowcs_s(&ind, hp, 8, (cs = "abcdefghijklmnopqrst", cs), 20);
        ERR(ESNOSPC);
        for (i = 8; i < 8 + 32; i++) {
            if (hp[i] != L'x') {
                debug_printf("%s %u  overflow at %u\n", __FUNCTION__, __LINE__,
                             (unsigned)i);
                errs++;
                break;
            }
        }

        for (i = 0; i < hsz; i++) {
            hp[i] = L'x';
        }
        rc = mbstowcs_s(&ind, hp, 8, (cs = "abc", cs), 20);
        ERR(EOK);
        INDCMP(!= 3);
        if (hp[0] != L'a' || hp[2] != L'c' || hp[3] != L'\0') {
            errs++;
        }
        for (i = 8; i < 8 + 32; i++) {
            if (hp[i] != L'x') {
                errs++;
                break;
            }
        }

        /* unknown dest size: dmax or len above RSIZE_MAX_WSTR */
        rc = mbstowcs_s(&ind, hp, RSIZE_MAX_WSTR + 1, (cs = "abc", cs), 3);
        ERR(ESLEMAX);
        rc = mbstowcs_s(&ind, hp, 8, (cs = "abc", cs), RSIZE_MAX_WSTR + 1);
        ERR(ESLEMAX);

        /* known dest size: dmax * sizeof(wchar_t) wraps around */
        hsz = (size_t)-1 / sizeof(wchar_t) + 1 + LEN;
        rc = mbstowcs_s(&ind, dest, hsz, (cs = "abc", cs), 3);
        ERR(ESLEMAX);

        /* known dest size, len exceeds it: clears only dmax */
        {
            struct {
                wchar_t name[4];
                wchar_t canary[4];
            } r;
            wmemset(r.name, L'x', 4);
            wmemset(r.canary, L'x', 4);
            hsz = 9;
            rc = mbstowcs_s(&ind, r.name, 4, (cs = "abc", cs), hsz);
            if (rc != EOK) {
                ERR(EOVERFLOW);
            }
            if (r.canary[0] != L'x' || r.canary[3] != L'x') {
                debug_printf("%s %u  Error cleared past dmax\n", __FUNCTION__,
                             __LINE__);
                errs++;
            }
        }

        /* src NULL: no clear of a NULL dest or with an invalid dmax */
        {
            static wchar_t *volatile vnodest = NULL;
            static const char *volatile vnosrc = NULL;
            hsz = 1;
            rc = mbstowcs_s(&ind, vnodest, hsz, vnosrc, 1);
            ERR(ESNULLP);
            wmemset(hp, L'x', 8 + 32);
            hsz = RSIZE_MAX_WSTR + 1;
            rc = mbstowcs_s(&ind, hp, hsz, vnosrc, 1);
            ERR(ESLEMAX);
            if (hp[0] != L'x') {
                debug_printf("%s %u  Error cleared\n", __FUNCTION__,
                             __LINE__);
                errs++;
            }
            rc = mbstowcs_s(&ind, hp, 8, vnosrc, 1);
            ERR(ESNULLP);
            WCHECK_SLACK(hp, 8);
            if (hp[8] != L'x') {
                debug_printf("%s %u  Error cleared past dmax\n", __FUNCTION__,
                             __LINE__);
                errs++;
            }
        }

        /* src longer than RSIZE_MAX_WSTR and dmax: ESNOSPC, not EOK */
        {
            char *lsrc = (char *)malloc(RSIZE_MAX_WSTR + 100);
            if (!lsrc) {
                return errs + 1;
            }
            memset(lsrc, 'a', RSIZE_MAX_WSTR + 99);
            lsrc[RSIZE_MAX_WSTR + 99] = '\0';
            rc = mbstowcs_s(&ind, hp, 8, (cs = lsrc, cs), 8);
            ERR(ESNOSPC);
            WCHECK_SLACK(hp, 8);
            free(lsrc);
        }

        /* partial overlap: src starts in dest, or runs into dest */
        {
            static wchar_t wbuf[16];
            wchar_t *volatile wp = wbuf;
            memset(wbuf, 0, sizeof(wbuf));
            strcpy((char *)(wp + 1), "abcdefg");
            rc = mbstowcs_s(&ind, wp, 16, (cs = (char *)(wp + 1), cs), 15);
            ERR(ESOVRLP);
            strcpy((char *)wp, "abcdefghijkl");
            rc = mbstowcs_s(&ind, wp + 2, 14, (cs = (char *)wp, cs), 13);
            ERR(ESOVRLP);
            /* but src ends before dest */
            strcpy((char *)wp, "abc");
            rc = mbstowcs_s(&ind, wp + 2, 14, (cs = (char *)wp, cs), 13);
            ERR(EOK);
            INDCMP(!= 3);
            if (wcscmp(&wbuf[2], L"abc")) {
                debug_printf("%s %u  Error\n", __FUNCTION__, __LINE__);
                errs++;
            }
        }
        free(hp);
    }

    /* illegal sequences (locale dependent) */
#ifdef HAVE_CYGWIN64
    return (errs);
#endif

    /* illegal initial */
    rc = mbstowcs_s(&ind, dest, LEN, (cs = "\xc0", cs), 1);
    /* TODO and this is legal on cygwin64 */
    ERR(EILSEQ);
    INDCMP(!= -1);
    WCHECK_SLACK(dest, LEN);

    rc = mbstowcs_s(&ind, dest, LEN, (cs = "\xc2", cs), 1);
    ERR(EILSEQ);
    INDCMP(!= -1);

    /* aliasing nul */
    rc = mbstowcs_s(&ind, dest, LEN, (cs = "\xc0\x80", cs), 2);
    ERR(EILSEQ);
    INDCMP(!= -1);

    /* aliasing slashes */
    rc = mbstowcs_s(&ind, dest, LEN, (cs = "\xc0\xaf", cs), 2);
    ERR(EILSEQ);
    INDCMP(!= -1);
    WCHECK_SLACK(dest, LEN);

    rc = mbstowcs_s(&ind, dest, LEN, (cs = "\xe0\x80\xaf", cs), 3);
    ERR(EILSEQ);
    INDCMP(!= -1);
    WCHECK_SLACK(dest, LEN);

    rc = mbstowcs_s(&ind, dest, LEN, (cs = "\xf0\x80\x80\xaf", cs), 4);
    ERR(EILSEQ);
    INDCMP(!= -1);
    WCHECK_SLACK(dest, LEN);

    rc = mbstowcs_s(&ind, dest, LEN, (cs = "\xf8\x80\x80\x80\xaf", cs), 5);
    ERR(EILSEQ);
    INDCMP(!= -1);
    WCHECK_SLACK(dest, LEN);

    rc = mbstowcs_s(&ind, dest, LEN, (cs = "\xfc\x80\x80\x80\x80\xaf", cs), 6);
    ERR(EILSEQ);
    INDCMP(!= -1);
    WCHECK_SLACK(dest, LEN);

    /* aliasing U+0080 */
    rc = mbstowcs_s(&ind, dest, LEN, (cs = "\xe0\x82\x80", cs), 3);
    ERR(EILSEQ);
    INDCMP(!= -1);
    WCHECK_SLACK(dest, LEN);

    /* aliasing U+07FF */
    rc = mbstowcs_s(&ind, dest, LEN, (cs = "\xe0\x9f\xbf", cs), 3);
    ERR(EILSEQ);
    INDCMP(!= -1);
    WCHECK_SLACK(dest, LEN);

    /* aliasing U+0800 */
    rc = mbstowcs_s(&ind, dest, LEN, (cs = "\xf0\x80\xa0\x80", cs), 4);
    ERR(EILSEQ);
    INDCMP(!= -1);
    WCHECK_SLACK(dest, LEN);

    /* aliasing U+FFFD */
    rc = mbstowcs_s(&ind, dest, LEN, (cs = "\xf0\x8f\xbf\xbd", cs), 4);
    ERR(EILSEQ);
    INDCMP(!= -1);
    WCHECK_SLACK(dest, LEN);

    /* check enough space for src and conversion errors */

    rc = mbstowcs_s(&ind, dest, 6, (cs = "abcdef", cs), 6);
    ERR_MSVC(ESNOSPC, ERANGE);
    WCHECK_SLACK(dest, 6);

    rc = mbstowcs_s(&ind, dest, 3, (cs = "\xf0\x8f\xbf\xbd", cs), 4);
    ERR(EILSEQ);
    INDCMP(!= -1);
    WCHECK_SLACK(dest, LEN);

    rc = mbstowcs_s(&ind, dest, LEN, (cs = "\x80\xbf\x80", cs), 3);
    ERR(EILSEQ);
    INDCMP(!= -1);
    WCHECK_SLACK(dest, LEN);

    rc = mbstowcs_s(&ind, dest, LEN, (cs = "\xfc\x80\x80\x80\x80\x80", cs), 6);
    ERR(EILSEQ);
    INDCMP(!= -1);
    WCHECK_SLACK(dest, LEN);

    /* more illegal, truncated and overlong sequences */
    {
        static const char *const bad[] = {
            "\xe2\x86",             /* truncated 3-byte */
            "\xe0\x80\x80",         /* overlong 3-byte */
            "\x80",                 /* lone continuation */
            "\xfe",
            "\xff",
            "ab\xc0\x80",           /* valid chars first */
            "abc\xe2\x86",
            "a\xffz"};
        size_t i;
        for (i = 0; i < sizeof(bad) / sizeof(bad[0]); i++) {
            size_t n = strlen(bad[i]);
            wmemset(dest, L'x', LEN);
            rc = mbstowcs_s(&ind, dest, LEN, bad[i], n);
            ERR(EILSEQ);
            INDCMP(!= -1);
            WCHECK_SLACK(dest, LEN);

            /* only counting, no dest */
            rc = mbstowcs_s(&ind, NULL, 0, bad[i], n);
            ERR(EILSEQ);
            INDCMP(!= -1);
        }
    }

    /* len > dmax with an illegal sequence: EILSEQ, no write past dmax */
    if (!use_msvcrt) {
        static volatile size_t hsz = 8 + 32;
        wchar_t *hp = (wchar_t *)malloc(hsz * sizeof(wchar_t));
        size_t i;

        if (!hp) {
            return errs + 1;
        }
        for (i = 0; i < hsz; i++) {
            hp[i] = L'x';
        }
        rc = mbstowcs_s(&ind, hp, 8,
                        (cs = "abcdefghijklmnopq\xc0\x80rst", cs), 20);
        ERR(EILSEQ);
        INDCMP(!= -1);
        for (i = 8; i < 8 + 32; i++) {
            if (hp[i] != L'x') {
                debug_printf("%s %u  overflow at %u\n", __FUNCTION__, __LINE__,
                             (unsigned)i);
                errs++;
                break;
            }
        }

        for (i = 0; i < hsz; i++) {
            hp[i] = L'x';
        }
        rc = mbstowcs_s(&ind, hp, 8, (cs = "ab\xff", cs), 20);
        ERR(EILSEQ);
        INDCMP(!= -1);
        for (i = 8; i < 8 + 32; i++) {
            if (hp[i] != L'x') {
                errs++;
                break;
            }
        }
        free(hp);
    }


    /* 5-byte sequence: beyond Unicode, rejected by strict libcs, but glibc
       decodes it as legacy U+200000 */
    wmemset(dest, L'x', LEN);
    rc = mbstowcs_s(&ind, dest, LEN, (cs = "\xf8\x88\x80\x80\x80", cs), 5);
    if (rc == 0) {
        INDCMP(!= 1);
    } else {
        ERR(EILSEQ);
        INDCMP(!= -1);
        WCHECK_SLACK(dest, LEN);
    }
    rc = mbstowcs_s(&ind, NULL, 0, cs, 5);
    if (rc == 0) {
        INDCMP(!= 1);
    } else {
        ERR(EILSEQ);
        INDCMP(!= -1);
    }
    /*--------------------------------------------------*/

    return (errs);
}

#endif

int main(void) {
#ifdef HAVE_WCHAR_H
    return (test_mbstowcs_s());
#else
    return 0;
#endif
}
