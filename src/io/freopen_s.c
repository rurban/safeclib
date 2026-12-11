/*------------------------------------------------------------------
 * freopen_s.c
 *
 * September 2017, Reini Urban
 * April 2026, Reini Urban
 *
 * Copyright (c) 2017,2026 by Reini Urban
 * All rights reserved.
 *
 * Permission is hereby granted, free of charge, to any person
 * obtaining a copy of this software and associated documentation
 * files (the "Software"), to deal in the Software without
 * restriction, including without limitation the rights to use,
 * copy, modify, merge, publish, distribute, sublicense, and/or
 * sell copies of the Software, and to permit persons to whom the
 * Software is furnished to do so, subject to the following
 * conditions:
 *
 * The above copyright notice and this permission notice shall be
 * included in all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,
 * EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES
 * OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND
 * NONINFRINGEMENT.  IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT
 * HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY,
 * WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR
 * OTHER DEALINGS IN THE SOFTWARE.
 *------------------------------------------------------------------
 */

#ifdef FOR_DOXYGEN
#include "safe_lib.h"
#else
#include "safeclib_private.h"
#include "io/safec_fopen.h"
#endif

/* conflicting API. HAVE_MINGW64/HAVE_MINGW32 scope this to mingw regardless
   of whether MINGW_HAS_SECURE_API/_STDIO_S_DEFINED are still set by the
   installed mingw-w64 headers (renamed/removed across releases). */
#if (defined(TEST_MSVCRT) && defined(HAVE_FREOPEN_S)) ||                       \
    (defined(MINGW_HAS_SECURE_API) || defined(_STDIO_S_DEFINED) ||             \
     (defined(HAVE_FREOPEN_S) &&                                               \
      (defined(HAVE_MINGW64) || defined(HAVE_MINGW32))))
#else

/**
 * @brief
 *    The \c freopen_s function first, attempts to close the file associated
 *    with the stream, ignoring any errors. Then, if filename is not null,
 *    attempts to open the file specified by filename using mode as if by
 *    fopen, and associates that file with the file stream pointed to by
 *    stream. If filename is a null pointer, then the function attempts to
 *    reopen the file that is already associated with stream (it is
 *    implementation defined which mode changes are allowed in this case).
 *
 * @remark SPECIFIED IN
 *    * C11 standard (ISO/IEC 9899:2011):
 *    K.3.5.2.2 The freopen_s function (p: 590)
 *    http://en.cppreference.com/w/c/io/freopen
 *
 * @param[out] newstreamptr pointer to a FILE stream that will be updated by
 * this function call
 * @param[in]  filename     file name to associate the file stream to
 * @param[in]  mode         as in fopen_s. Without a leading 'u', a file
 *                          created by a 'w' or 'a' mode gets owner-only
 *                          permissions: it is created with them before it is
 *                          reopened.
 * @param[in]  stream       the file stream to modify
 *
 * @pre Neither streamptr, stream nor mode shall be a null pointer.
 *
 * If the file was reopened successfully, then the pointer to the FILE
 * pointed to by newstreamptr will be set to the pointer to the object
 * controlling the opened file. Otherwise, the pointer to the FILE pointed
 * to by newstreamptr will be set to a null pointer.
 *
 * @return The freopen_s function returns zero if it reopened the
 *         file. If not or there was a
 *         runtime-constraint violation, freopen_s returns a nonzero error
 * code, and sets newstreamptr to NULL. If there is a runtime-constraint
 * violation, freopen_s does not attempt to reopen the file. Sets the
 * newstreamptr on success.
 * @retval  EOK        on success
 * @retval  ESNULLP    when any argument is a NULL pointer
 * @retval  > 0        any other errno. ESNOTFND when freopen() did not set
 *                     errno.
 */

EXPORT errno_t freopen_s(FILE *restrict *restrict newstreamptr,
                         const char *restrict filename,
                         const char *restrict mode, FILE *restrict stream) {
#ifdef SAFEC_PRIVATE_CREATE
    char nox[64]; /* mode without 'x' */
#endif

    if (unlikely(newstreamptr == NULL)) {
        invoke_safe_str_constraint_handler("freopen_s: newstreamptr is null",
                                           NULL, ESNULLP);
        return ESNULLP;
    }
    *newstreamptr = NULL;

    if (unlikely(mode == NULL)) {
        invoke_safe_str_constraint_handler("freopen_s: mode is null", NULL,
                                           ESNULLP);
        return ESNULLP;
    }

    if (unlikely(stream == NULL)) {
        invoke_safe_str_constraint_handler("freopen_s: stream is null", NULL,
                                           ESNULLP);
        return ESNULLP;
    }

    if (mode[0] == 'u' && (mode[1] == 'w' || mode[1] == 'a'))
        mode++;
#ifdef SAFEC_PRIVATE_CREATE
    else if (filename && safec_create_oflags(mode) >= 0) {
        /* create a new file with owner-only permissions. freopen() then
           opens the existing file, which keeps them */
        const int fd =
            open(filename, O_WRONLY | O_CREAT | O_EXCL, SAFEC_PRIVATE_PERM);
        if (fd >= 0) {
            close(fd);
            if (safec_create_oflags(mode) & O_EXCL) {
                /* we created it exclusively, so "wx" must not fail now */
                size_t i = 0;
                int ext = 0; /* after the ',' of a ",ccs=" extension */
                const char *p = mode;
                for (; *p && i < sizeof(nox) - 1; p++) {
                    if (*p == ',')
                        ext = 1;
                    if (*p != 'x' || ext)
                        nox[i++] = *p;
                }
                nox[i] = '\0';
                if (*p) /* too long: let freopen create it, by default */
                    unlink(filename);
                else
                    mode = nox;
            }
        }
    }
#endif

    errno = 0;
    *newstreamptr = freopen(filename, mode, stream);

    if (unlikely(*newstreamptr == NULL)) {
        char errstr[128];
        /* never EOK without a stream. the handler may change errno */
        errno_t err = errno ? errno : ESNOTFND;
        snprintf(errstr, sizeof errstr, "freopen_s: %s", strerror(err));
        /* strerror() resets errno for unknown codes, e.g. on macOS */
        errno = err;
        invoke_safe_str_constraint_handler(errstr, NULL, err);
        return err;
    }

    return EOK;
}

#endif /* MINGW_HAS_SECURE_API */
