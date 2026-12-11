/*------------------------------------------------------------------
 * test_fopen_s
 * File 'io/fopen_s.c'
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

#define TMP "tmpfopen"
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

#ifdef HAVE_FOPEN_S
#define HAVE_NATIVE 1
#else
#define HAVE_NATIVE 0
#endif
#include "test_msvcrt.h"
int test_fopen_s(void);

#ifdef _MSC_VER
/* The UCRT's own fopen_s is used, which aborts the process in its invalid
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

int test_fopen_s(void) {
    errno_t rc;
    int errs = 0;
    FILE *tmp;

    /*--------------------------------------------------*/

#ifdef _MSC_VER
    _set_invalid_parameter_handler(ignore_invalid_parameter);
#endif
    print_msvcrt(use_msvcrt);
    rc = fopen_s(NULL, TMP, "r");
    init_msvcrt(rc == ESNULLP, &use_msvcrt);
    ERR_MSVC(ESNULLP, EINVAL);

    tmp = (FILE *)1;
    rc = fopen_s(&tmp, NULL, "r");
    ERR_MSVC(ESNULLP, EINVAL);
    if (!use_msvcrt && tmp != NULL) {
        debug_printf("%s %u  Error stream not nulled\n", __FUNCTION__,
                     __LINE__);
        errs++;
    }

    tmp = (FILE *)1;
    rc = fopen_s(&tmp, TMP, NULL);
    ERR_MSVC(ESNULLP, EINVAL);
    if (!use_msvcrt && tmp != NULL) {
        debug_printf("%s %u  Error stream not nulled\n", __FUNCTION__,
                     __LINE__);
        errs++;
    }

    /*--------------------------------------------------*/

    rc = fopen_s(&tmp, TMP, "w");
    ERR(0);
    if (rc == 0)
        fclose(tmp);

#ifdef TEST_PERMS
    if (!use_msvcrt) {
        const mode_t old = umask(0);
        int p;
        /* K.3.5.2.1p7: created without 'u': owner-only permissions */
        unlink(TMP);
        rc = fopen_s(&tmp, TMP, "w");
        ERR(0);
        if (rc == 0)
            fclose(tmp);
        p = perms();
        if (p != 0600) {
            debug_printf("%s %u  Error perms=%o\n", __FUNCTION__, __LINE__, p);
            errs++;
        }
        unlink(TMP);
        rc = fopen_s(&tmp, TMP, "a+");
        ERR(0);
        if (rc == 0) {
            fputs("x", tmp); /* readable and writable */
            rewind(tmp);
            if (fgetc(tmp) != 'x') {
                debug_printf("%s %u  Error a+ not readable\n", __FUNCTION__,
                             __LINE__);
                errs++;
            }
            fclose(tmp);
        }
        p = perms();
        if (p != 0600) {
            debug_printf("%s %u  Error perms=%o\n", __FUNCTION__, __LINE__, p);
            errs++;
        }
        /* 'x' on an existing file */
        tmp = (FILE *)1;
        rc = fopen_s(&tmp, TMP, "wx");
        ERR(EEXIST);
        if (tmp != NULL) {
            debug_printf("%s %u  Error stream not nulled\n", __FUNCTION__,
                         __LINE__);
            errs++;
        }
        /* an existing file keeps its permissions */
        chmod(TMP, 0644);
        rc = fopen_s(&tmp, TMP, "w");
        ERR(0);
        if (rc == 0)
            fclose(tmp);
        p = perms();
        if (p != 0644) {
            debug_printf("%s %u  Error perms=%o\n", __FUNCTION__, __LINE__, p);
            errs++;
        }
        /* 'u': default permissions */
        unlink(TMP);
        rc = fopen_s(&tmp, TMP, "uwx");
        ERR(0);
        if (rc == 0)
            fclose(tmp);
        p = perms();
        if (p != 0666) {
            debug_printf("%s %u  Error perms=%o\n", __FUNCTION__, __LINE__, p);
            errs++;
        }
        umask(old);
    }
#endif

    if (!use_msvcrt) {
        /* Annex K mode with default permissions */
        rc = fopen_s(&tmp, TMP, "uw");
        ERR(0);
        if (rc == 0)
            fclose(tmp);
    }

    tmp = (FILE *)1;
    rc = fopen_s(&tmp, "<xx", "r");
    NOERR(); /* ENOENT or 0 */
    if (!use_msvcrt && (rc == 0) != (tmp != NULL)) {
        debug_printf("%s %u  Error rc=%d stream=%p\n", __FUNCTION__, __LINE__,
                     (int)rc, (void *)tmp);
        errs++;
    }

    /*--------------------------------------------------*/

    unlink(TMP);

    return (errs);
}

#ifndef __KERNEL__
/* simple hack to get this to work for both userspace and Linux kernel,
   until a better solution can be created. */
int main(void) { return (test_fopen_s()); }
#endif
