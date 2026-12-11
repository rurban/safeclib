/*------------------------------------------------------------------
 * safec_fopen.h - Annex K file creation permissions for fopen_s, freopen_s
 *
 * Copyright (c) 2026 Reini Urban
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

#ifndef __SAFEC_FOPEN_H__
#define __SAFEC_FOPEN_H__

/* K.3.5.2.1p7: unless the mode string begins with 'u', a file created with
   a 'w' or 'a' mode gets a file permission that prevents other users from
   accessing it, to the extent the system supports it. POSIX has open(2)
   modes for that, but no exclusive (non-shared) access. */
#if defined(HAVE_FCNTL_H) && defined(HAVE_SYS_STAT_H) &&                       \
    defined(HAVE_FDOPEN) && !defined(_WIN32)
#define SAFEC_PRIVATE_CREATE 1
#include <fcntl.h>
#include <sys/stat.h>
#ifdef HAVE_UNISTD_H
#include <unistd.h>
#endif

#define SAFEC_PRIVATE_PERM (S_IRUSR | S_IWUSR)

/* The open(2) flags for a 'w' or 'a' mode, else -1. Only the chars before
   a ',' are the mode, the rest is a glibc extension (",ccs="). */
static inline int safec_create_oflags(const char *mode) {
    int flags;
    const char *p;
    if (mode[0] != 'w' && mode[0] != 'a')
        return -1;
    flags = O_CREAT | (mode[0] == 'w' ? O_TRUNC : O_APPEND);
    for (p = mode + 1; *p && *p != ','; p++) {
        if (*p == '+')
            flags |= O_RDWR;
        else if (*p == 'x')
            flags |= O_EXCL;
#ifdef O_CLOEXEC
        else if (*p == 'e')
            flags |= O_CLOEXEC;
#endif
    }
    if (!(flags & O_RDWR))
        flags |= O_WRONLY;
    return flags;
}
#endif

#endif /* __SAFEC_FOPEN_H__ */
