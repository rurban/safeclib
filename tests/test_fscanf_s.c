/*------------------------------------------------------------------
 * test_fscanf_s
 * File 'io/fscanf_s.c'
 * Lines executed:86.96% of 23
 *
 *------------------------------------------------------------------
 */

#include "test_private.h"
#include "safe_str_lib.h"
#include <stdio.h>
#include <stdarg.h>
#include <unistd.h>

#ifdef HAVE_FSCANF_S
#define HAVE_NATIVE 1
#else
#define HAVE_NATIVE 0
#endif
#include "test_msvcrt.h"

#define LEN (128)

static char str1[LEN];
static char str2[LEN];
#define TMP "tmpscanf"
static FILE *stream = NULL;
void stuff_stream(const char *dest);
int test_fscanf_s(void);

void stuff_stream(const char *dest) {
    if (!stream)
        stream = fopen(TMP, "w+");
    else
        rewind(stream);
    fprintf(stream, "%s\n", dest);
    rewind(stream);
}

int test_fscanf_s(void) {
    errno_t rc;
    int32_t ind;
    int i1;
    size_t len1;
    size_t len2;
    size_t len3;
    int errs = 0;

    /*--------------------------------------------------*/

    print_msvcrt(use_msvcrt);
#ifndef HAVE_CT_BOS_OVR
    EXPECT_BOS("empty stream")
    GCC_DIAG_IGNORE(-Wformat-zero-length)
    rc = fscanf_s(NULL, "");
    GCC_DIAG_RESTORE
    init_msvcrt(errno == ESNULLP, &use_msvcrt);
    ERREOF_MSVC(ESNULLP, EINVAL);

    stuff_stream("1");
    EXPECT_BOS("empty fmt")
    rc = fscanf_s(stream, NULL);
    ERREOF_MSVC(ESNULLP, EINVAL);
#endif

    stuff_stream("1");
    rc = fscanf_s(stream, "%s", NULL);
    ERREOF_MSVC(ESNULLP, EINVAL);

    /*--------------------------------------------------*/

    stuff_stream("      24");
    GCC_DIAG_IGNORE(-Wformat-extra-args)
    rc = fscanf_s(stream, "%s %%n", str2, LEN);
    GCC_DIAG_RESTORE
#ifdef BSD_LIKE
    if (rc != -1) { /* BSD's return -1 on %%n */
        printf("%s %u wrong fscanf(\"\",L\"%%n\"): %d\n", __FUNCTION__,
               __LINE__, (int)rc);
    }
#else
    if (rc != 1) {
        printf("flapping tests - abort\n");
        return errs;
    }
    ERR(1);
    ERRNO(0);
#endif

    stuff_stream("      24");
    rc = fscanf_s(stream, " %d", &i1);
    ERR(1);
    ERRNO(0);
    if (i1 != 24) {
        debug_printf("%s %u wrong arg: %d\n", __FUNCTION__, __LINE__, i1);
        errs++;
    }

    /*--------------------------------------------------*/

    strcpy(str1, "aaaaaaaaaa");
    stuff_stream(str1);

    GCC_DIAG_IGNORE(-Wformat-extra-args)
    rc = fscanf_s(stream, "%s", str2, LEN);
    GCC_DIAG_RESTORE
    if (rc != 1) {
        printf("flapping tests - abort\n");
        return errs;
    }
    ERR(1)
    len2 = strlen(str2);
    len3 = strlen(str1);
    if (len3 != len2) {
#ifdef DEBUG
        len1 = strlen(str1);
#endif
        debug_printf("%s %u lengths wrong: %d  %d  %d \n", __FUNCTION__,
                     __LINE__, (int)len1, (int)len2, (int)len3);
        errs++;
    }

    /*--------------------------------------------------*/

    stuff_stream("keep it simple");

    GCC_DIAG_IGNORE(-Wformat-extra-args)
    rc = fscanf_s(stream, "%s", str2, LEN);
    GCC_DIAG_RESTORE
    ERR(1);
    EXPSTR(str2, "keep");

    /*--------------------------------------------------*/

    strcpy(str1, "qqweqq");
    stuff_stream(str1);

    GCC_DIAG_IGNORE(-Wformat-extra-args)
    rc = fscanf_s(stream, "%s", str2, LEN);
    GCC_DIAG_RESTORE
    NOERR();
    EXPSTR(str2, str1);

    /*--------------------------------------------------*/

    /* overlapping works fine on darwin, different on linux glibc */
    /*
    strcpy(str1, "12345678901234567890");

    rc = fscanf_s(stream, "%s", &str1[7]);
    ERR(1);
    EXPSTR(str1, "123456712345678901234567890");

    strcpy(str1, "123456789");

    rc = fscanf_s(stream, "%s", &str1[8]);
    ERR(1);
    EXPSTR(str1, "12345678123456789");
    */

    /*--------------------------------------------------*/

    stuff_stream("      24");
    GCC_DIAG_IGNORE(-Wformat)
    GCC_DIAG_IGNORE(-Wformat-extra-args)
    rc = fscanf_s(stream, "%s %n", str2, LEN, &ind);
    GCC_DIAG_RESTORE
    ERREOF(EINVAL);

    /*--------------------------------------------------*/

    /* the input after the first conversion is still there for the next
       call */
    {
        int i2 = 0;
        stuff_stream("1 2");
        i1 = 0;
        rc = fscanf_s(stream, "%d", &i1);
        ERR(1);
        rc = fscanf_s(stream, "%d", &i2);
        ERR(1);
        if (i1 != 1 || i2 != 2) {
            debug_printf("%s %u  Error i1=%d i2=%d\n", __FUNCTION__, __LINE__,
                         i1, i2);
            errs++;
        }
        if (fgetc(stream) != '\n') {
            debug_printf("%s %u  Error newline lost\n", __FUNCTION__,
                         __LINE__);
            errs++;
        }
    }

    /*--------------------------------------------------*/

    str1[0] = '\0';
    stuff_stream(str1);

    GCC_DIAG_IGNORE(-Wformat-extra-args)
    rc = fscanf_s(stream, "%s", str2, LEN);
    GCC_DIAG_RESTORE
    if (rc != 1) {
        printf("flapping tests - abort\n");
        return errs;
    }
    ERR(1); /* unspecified behaviour */
    /*EXPNULL(str2) TODO. Got "eep" */

    /*--------------------------------------------------*/

#if !defined(USE_MSVCRT) && !defined(PRINTF_DISABLE_SUPPORT_FLOAT)
    {
        /* a failed exponent is pushed back char by char, also across a
           refill of the stream scanner's buffer */
        char big[260];
        double d;
        char c1, c2, c3;

        memset(big, '1', 255);
        strcpy(&big[255], "ex");
        stuff_stream(big);
        d = 0.0;
        c1 = c2 = 0;
        rc = fscanf_s(stream, "%lf%c%c", &d, &c1, (rsize_t)1, &c2, (rsize_t)1);
        ERR(3);
        if (c1 != 'e' || c2 != 'x' || d < 1e254) {
            debug_printf("%s %u  Error c1=%d c2=%d\n", __FUNCTION__, __LINE__,
                         c1, c2);
            errs++;
        }

        strcpy(&big[254], "e+x");
        stuff_stream(big);
        c1 = c2 = c3 = 0;
        rc = fscanf_s(stream, "%lf%c%c%c", &d, &c1, (rsize_t)1, &c2,
                      (rsize_t)1, &c3, (rsize_t)1);
        ERR(4);
        if (c1 != 'e' || c2 != '+' || c3 != 'x') {
            debug_printf("%s %u  Error c1=%d c2=%d c3=%d\n", __FUNCTION__,
                         __LINE__, c1, c2, c3);
            errs++;
        }
    }
#endif

    /*--------------------------------------------------*/

    fclose(stream);

#if 0
    strcpy(str1, "qqweqq");
    stuff_stream(str1);
    /* would block reading */
    rc = fscanf_s(stream, "%s", str2, LEN);
#endif

    /*--------------------------------------------------*/

    unlink(TMP);

    /*--------------------------------------------------*/

    /* read from a write-only stream: EOF with errno set */
    {
        FILE *wo = fopen(TMP "w", "w");
        if (wo) {
            errno = 0;
            rc = fscanf_s(wo, "%d", &i1);
            ERR(EOF);
            if (errno != EBADF) {
                debug_printf("%s %u  Error errno=%d \n", __FUNCTION__, __LINE__,
                             errno);
                errs++;
            }
            fclose(wo);
            unlink(TMP "w");
        }
    }

    /*--------------------------------------------------*/

    return (errs);
}

int main(void) { return (test_fscanf_s()); }
