/*------------------------------------------------------------------
 * test_freopen_s
 * File 'io/freopen_s.c'
 * Lines executed:100.00% of 18
 *
 *------------------------------------------------------------------
 */

#include "test_private.h"
#include "safe_lib.h"
#include <unistd.h>
#ifdef _MSC_VER
#include <stdlib.h>
#endif

#define TMP "tmpfreopen"
#if defined(HAVE_SYS_STAT_H) && defined(HAVE_FCNTL_H) &&                       \
    defined(HAVE_FDOPEN) && !defined(_WIN32)
#include <sys/stat.h>
#define TEST_PERMS
/* the permission bits of TMP, or -1 */
static int perms(void) {
    struct stat st;
    return stat(TMP, &st) ? -1 : (int)(st.st_mode & 0777);
}
#endif

#ifdef HAVE_FREOPEN_S
#define HAVE_NATIVE 1
#else
#define HAVE_NATIVE 0
#endif
#include "test_msvcrt.h"
int test_freopen_s(void);

#ifdef _MSC_VER
/* The UCRT's own freopen_s is used, which aborts the process in its invalid
   parameter handler (0xc0000417) instead of returning EINVAL. */
static void __cdecl ignore_invalid_parameter(const wchar_t *expr,
                                             const wchar_t *func,
                                             const wchar_t *file,
                                             unsigned int line,
                                             uintptr_t reserved) {
    (void)expr;
    (void)func;
    (void)file;
    (void)line;
    (void)reserved;
}
#endif

int test_freopen_s(void) {
    errno_t rc;
    int errs = 0;
    FILE *tmp, *newf;
    FILE *file = stdin;

    /*--------------------------------------------------*/
#ifdef _MSC_VER
    _set_invalid_parameter_handler(ignore_invalid_parameter);
#endif
    print_msvcrt(use_msvcrt);

    rc = freopen_s(NULL, TMP, "r", file);
    init_msvcrt(rc == ESNULLP, &use_msvcrt);
    ERR_MSVC(ESNULLP, EINVAL);

    tmp = (FILE *)1;
    rc = freopen_s(&tmp, TMP, NULL, file);
    ERR_MSVC(ESNULLP, EINVAL);
    if (!use_msvcrt && tmp != NULL) {
        debug_printf("%s %u  Error stream not nulled\n", __FUNCTION__,
                     __LINE__);
        errs++;
    }

    tmp = (FILE *)1;
    rc = freopen_s(&tmp, TMP, "r", NULL);
    ERR_MSVC(ESNULLP, EINVAL);
    if (!use_msvcrt && tmp != NULL) {
        debug_printf("%s %u  Error stream not nulled\n", __FUNCTION__,
                     __LINE__);
        errs++;
    }

    /*--------------------------------------------------*/

    rc = freopen_s(&tmp, TMP, "r", file);
    ERR(ENOENT)
    if (errno)
        ERRNO(ENOENT);

    /*--------------------------------------------------*/

    /* TODO: fails with asan and valgrind on some glibc systems (not repro)
       in strlen or __open_nocancel. glibc bug. */
#ifndef __GLIBC__
#ifndef HAVE_ASAN
    file = stdin;
    rc = freopen_s(&tmp, NULL, "rb", file);
    if (rc == 0) {
        ERR(0); /* EINVAL or EFAULT */
        if (errno)
            ERRNO(EINVAL);
    }
#endif
#endif

    /*--------------------------------------------------*/

    tmp = fopen(TMP, "w");
    if (tmp == NULL) {
        puts("fopen failed: %m");
        return errs + 1;
    }

    fputs("Hello 1\n", tmp);
    rc = freopen_s(&newf, TMP, "a+", tmp);
    ERR(0);
    fputs("Hello 2\n", newf);
    fclose(newf);

#ifdef TEST_PERMS
    if (!use_msvcrt) {
        const mode_t old = umask(0);
        int p;
        /* K.3.5.2.2: created without 'u': owner-only permissions */
        unlink(TMP);
        tmp = tmpfile();
        rc = freopen_s(&newf, TMP, "w", tmp);
        ERR(0);
        if (rc == 0)
            fclose(newf);
        p = perms();
        if (p != 0600) {
            debug_printf("%s %u  Error perms=%o\n", __FUNCTION__, __LINE__, p);
            errs++;
        }
        /* 'x' on an existing file */
        tmp = tmpfile();
        rc = freopen_s(&newf, TMP, "wx", tmp);
        ERR(EEXIST);
        /* 'x' on a new file, created exclusively by us */
        unlink(TMP);
        tmp = tmpfile();
        rc = freopen_s(&newf, TMP, "w+x", tmp);
        ERR(0);
        if (rc == 0) {
            fputs("Hello 3\n", newf);
            fclose(newf);
        }
        p = perms();
        if (p != 0600) {
            debug_printf("%s %u  Error perms=%o\n", __FUNCTION__, __LINE__, p);
            errs++;
        }
        /* 'u': default permissions */
        unlink(TMP);
        tmp = tmpfile();
        rc = freopen_s(&newf, TMP, "ua", tmp);
        ERR(0);
        if (rc == 0)
            fclose(newf);
        p = perms();
        if (p != 0666) {
            debug_printf("%s %u  Error perms=%o\n", __FUNCTION__, __LINE__, p);
            errs++;
        }
        umask(old);
    }
#endif

    /*--------------------------------------------------*/

    unlink(TMP);

    return (errs);
}

int main(void) { return (test_freopen_s()); }
