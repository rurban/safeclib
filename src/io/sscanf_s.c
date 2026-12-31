/*------------------------------------------------------------------
 * sscanf_s.c
 *
 * September 2017, Reini Urban
 * February 2022, Reini Urban
 *
 * Copyright (c) 2017,2022 by Reini Urban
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
#include "io/safec_file.h"
#endif

/**
 * @brief
 *    The \c sscanf_s function reads a formatted string, and writes
 *    to a list of arguments.
 *    Reaching the end of the string is equivalent to reaching the
 *    end-of-file condition for \c fscanf.
 *
 * @remark SPECIFIED IN
 *    * C11 standard (ISO/IEC 9899:2011):
 *    K.3.5.3.7 The sscanf_s function (p: 596)
 *    http://en.cppreference.com/w/c/io/fscanf
 *
 * @param[in]   buffer pointer to a null-terminated string to read from
 * @param[in]   fmt    format-control string.
 * @param[out]  ...    arguments to write to
 *
 * @pre Neither \c buffer nor \c fmt shall be a null pointer.
 * @pre \c fmt shall not contain the conversion specifier \c %n
 * @pre None of the arguments corresponding to \c %s is a null pointer.
 * @pre No encoding error shall occur.
 * @pre \c %c, \c %s, and \c %[ conversion specifiers each expect two
 *      arguments (the usual pointer and a value of type \c rsize_t
 *      indicating the size of the receiving array, which may be 1
 *      when reading with a \c %c into a single character) and
 *      except that the following errors are detected at runtime and
 *      call the currently installed constraint handler function.
 *
 * @note Deviations of the whole scanf_s family from glibc:
 *       - A float is scanned up to the longest valid prefix, as in musl:
 *         "1e+x" gives 1. C11 7.21.6.2p9 and glibc fail here.
 *       - In a \c %[ set a \c - which is not first, last or part of a
 *         plain \c a-b range is parsed differently (implementation-defined).
 *       - \c %lc, \c %ls and \c %l[ in the C locale: a byte above 0x7f
 *         fails with EILSEQ and EOF, where glibc has a matching failure or
 *         converts it for \c %l[. A NUL byte in a stream is stored as
 *         L'\\0' with \c %ls, where glibc fails.
 *
 * @return Number of receiving arguments successfully assigned, or \c EOF
 *         if read failure occurs before the first receiving argument
 *         was assigned or if there is a runtime constraint
 *         violation.
 *
 * @retval  > 0  on success, the number of arguments assigned
 * @retval  EOF  on error
 *
 * @see
 *    vsscanf_s(), swscanf_s(), vsnprintf_s()
 *
 */

EXPORT int sscanf_s(const char *restrict buffer, const char *restrict fmt,
                    ...) {
    va_list ap;
    int ret;
#if defined(HAVE_STRSTR)
    char *p;
#endif
    /* positional: sdcc miscompiles designated initializers with
       --stack-auto */
    _SAFEC_FILE sf = {NULL,
                      (unsigned char *)(void *)buffer,
                      0,
                      (void *)buffer,
                      NULL,
                      NULL,
                      safec_string_read,
                      -1,
                      NULL,
                      0,
                      0};

    if (unlikely(buffer == NULL)) {
        invoke_safe_str_constraint_handler("sscanf_s: buffer is null", NULL,
                                           ESNULLP);
        errno = ESNULLP;
        return EOF;
    }

    if (unlikely(fmt == NULL)) {
        invoke_safe_str_constraint_handler("sscanf_s: fmt is null", NULL,
                                           ESNULLP);
        errno = ESNULLP;
        return EOF;
    }

#if defined(HAVE_STRSTR)
    if (unlikely((p = strstr((char *)fmt, "%n")))) {
        if ((p - fmt == 0) || *(p - 1) != '%') {
            invoke_safe_str_constraint_handler("sscanf_s: illegal %n", NULL,
                                               EINVAL);
            errno = EINVAL;
            return EOF;
        }
    }
#elif defined(HAVE_STRCHR)
    if (unlikely((p = strchr(fmt, flen, 'n')))) {
        /* at the beginning or if inside, not %%n */
        if (((p - fmt >= 1) && *(p - 1) == '%') &&
            ((p - fmt == 1) || *(p - 2) != '%')) {
            invoke_safe_str_constraint_handler("sscanf_s: illegal %n", NULL,
                                               EINVAL);
            errno = EINVAL;
            return EOF;
        }
    }
#endif

    errno = 0;
    va_start(ap, fmt);
    // ret = vsscanf(buffer, fmt, ap);
    ret = _safec_vfscanf_impl(&sf, "sscanf_s", fmt, ap, 1);
    va_end(ap);

    if (unlikely(ret < 0)) { /* always -1 EOF */
        char errstr[128] = "sscanf_s: ";
        { /* strerror() resets errno for unknown codes, e.g. on macOS */
            int saved_errno = errno;
            strcat(errstr, strerror(saved_errno));
            errno = saved_errno;
        }
        invoke_safe_str_constraint_handler(errstr, NULL, errno);
    }

    return ret;
}
