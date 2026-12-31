/*------------------------------------------------------------------
 * ctime_s.c
 *
 * September 2017, Reini Urban
 *
 * Copyright (c) 2017 by Reini Urban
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

#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif

#ifdef FOR_DOXYGEN
#include "safe_lib.h"
#else
#include "safeclib_private.h"
#include <time.h>
#endif

#if defined(TEST_MSVCRT) && defined(HAVE_CTIME_S)
#else

/*
#if defined(HAVE_CTIME_R)
char *ctime_r(const time_t *, char *);
#endif
*/

/**
 * @def ctime_s(dest,dmax,timer)
 * @brief
 *    The \c ctime_s function converts the given time since epoch to a
 *    calendar local time and then to a textual representation, as if by
 *    calling <tt>asctime_s(buffer, bufsz, localtime_s(time, &(struct
 * tm){0}))</tt>. The message is copied into the user-provided \c dest buffer,
 * which is guaranteed to be null-terminated.
 *
 * @details
 *    No more than dmax-1 bytes are written, the buffer is always
 *    null-terminated. The function does not support localization.
 *    Uses the re-entrant \c ctime_r() if available.
 *    With \c ctime_r() and dmax < 120 the result is copied by
 *    \c strcpy_s, which nulls the rest of dest (with
 *    SAFECLIB_STR_NULL_SLACK). With dmax >= 120 \c ctime_r() writes
 *    directly into dest, and the bytes after the terminating NUL are not
 *    cleared.
 *
 * @remark SPECIFIED IN
 *    * C11 standard (ISO/IEC 9899:2011):
 *    K.3.8.2.2 The ctime_s function (p: 624-625)
 *    http://en.cppreference.com/w/c/chrono/ctime
 *    * ISO/IEC TR 24731, Programming languages, environments
 *    and system software interfaces, Extensions to the C Library,
 *    Part I: Bounds-checking interfaces
 *
 * @param[out]  dest    pointer to a user-provided string buffer.
 * @param[in]   dmax    restricted maximum length of dest
 * @param[in]   timer   pointer to a epoch (long, seconds since 1970)
 *
 * @pre dest and timer shall not be a null pointer.
 * @pre dmax shall not be less than 26
 * @pre dmax shall not be greater than RSIZE_MAX_STR and size of dest
 *
 * @return  Zero if the entire message was successfully stored in dest,
 *          non-zero otherwise.
 * @retval  EOK        on success
 * @retval  ESNULLP    when dest or tm is a NULL pointer
 * @retval  ESLEMIN    when dmax < 26 or *timer < 0
 * @retval  ESLEMAX    when dmax > RSIZE_MAX_STR.
 *                     Or when *timer >= 253402300800, the year 10000,
 *                     resp. INT32_MAX with a 32bit time_t.
 * @retval  EOVERFLOW  when dmax > size of dest (optionally, when the compiler
 *                     knows the object_size statically)
 * @retval  ESLEWRNG   when dmax != size of dest and --enable-error-dmax
 * @retval  ESNOSPC    when dmax is too small for the result buffer
 * @retval  -1         when ctime_r or ctime returned NULL. E.g. in
 *                     timezones east of UTC with a *timer just below the
 *                     limit, which is the year 10000 in local time.
 *
 * @note
 *    ctime returns a pointer to static data and is not thread-safe. In
 *    addition, it modifies the static tm object which may be shared with gmtime
 *    and localtime. POSIX marks this function obsolete and recommends strftime
 *    instead. The C standard also recommends strftime instead of ctime and
 *    ctime_s because strftime is more flexible and locale-sensitive.  The
 *    behavior of ctime may be undefined for the values of time_t that result
 *    in the string longer than 25 characters (e.g. year 10000).
 *
 * @see
 *    asctime_s()
 */

#ifdef FOR_DOXYGEN
errno_t ctime_s(char *dest, rsize_t dmax, const time_t *timer)
#else
EXPORT errno_t _ctime_s_chk(char *dest, rsize_t dmax, const time_t *timer,
                            const size_t destbos)
#endif
{
    const char *buf;
    size_t len;

    CHK_DEST_NULL("ctime_s")
    if (unlikely(dmax < 26)) {
        if (dmax && destbos) /* not into a known empty dest */
            *dest = '\0';
        invoke_safe_str_constraint_handler("ctime_s: dmax is too small", dest,
                                           ESLEMIN);
        return ESLEMIN;
    }
    if (destbos == BOS_UNKNOWN) {
        CHK_DMAX_MAX("ctime_s", RSIZE_MAX_STR)
        BND_CHK_PTR_BOUNDS(dest, dmax);
    } else {
        CHK_DEST_OVR_CLEAR("ctime_s", destbos)
        if (unlikely(destbos < 26)) {
            invoke_safe_str_constraint_handler("ctime_s: dmax is too small",
                                               dest, ESLEMIN);
            return ESLEMIN;
        }
    }

    if (unlikely(timer == NULL)) {
        handle_error(dest, dmax, "ctime_s: timer is null", ESNULLP);
        return ESNULLP;
    }
    if (unlikely(*timer < 0)) {
        handle_error(dest, dmax, "ctime_s: timer is <0", ESLEMIN);
        return ESLEMIN;
    }
    /* 32bit have a lower limit: -Werror=type-limits (long) */
    if (unlikely(*timer >= MAX_TIME_T_STR)) { /* year 10000 */
        handle_error(dest, dmax, "ctime_s: timer is too large", ESLEMAX);
        return ESLEMAX;
    }

#if defined(HAVE_CTIME_R)
    if (dmax >= 120) { /* glibc reserves 114 */
        buf = ctime_r(timer, dest);
        if (!buf) {
#ifdef SAFECLIB_STR_NULL_SLACK
            memset(dest, 0, dmax);
#else
            *dest = '\0';
#endif
            return -1;
        }
    } else {
        char tmp[120];
        buf = ctime_r(timer, tmp);
        if (!buf) {
            *dest = '\0';
            return -1;
        }
        len = strlen(buf);
        if (likely(len < dmax)) {
            strcpy_s(dest, dmax, buf);
            return EOK;
        } else {
            goto esnospc;
        }
    }
#else
    buf = ctime(timer);
    if (0)
        goto esnospc;
#endif
    if (!buf) {
        *dest = '\0';
        return -1;
    }
    len = strlen(buf);

    if (unlikely(len >= dmax)) {
    esnospc:
        handle_error(dest, dmax, "ctime_s: dmax is too small", ESNOSPC);
        return ESNOSPC;
    }
#ifndef HAVE_CTIME_R
    /* no nested strcpy_s: with a known dest size dmax may exceed
       RSIZE_MAX_STR */
    memcpy(dest, buf, len + 1);
#ifdef SAFECLIB_STR_NULL_SLACK
    memset(&dest[len + 1], 0, dmax - len - 1);
#endif
#endif

    return EOK;
}

#endif /* TEST_MSVCRT */
