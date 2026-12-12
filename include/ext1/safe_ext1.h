/*------------------------------------------------------------------
 * safe_ext1.h -- Safe C Library
 *
 * The types shared by string_s.h and wchar_s.h
 *
 * Copyright (c) 2026 by Reini Urban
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

#ifndef __SAFE_EXT1_H__
#define __SAFE_EXT1_H__

#include <stddef.h>

/* C11 K.3.2 errno.h, K.3.3 stddef.h, like safe_types.h.
   No __STDC_LIB_EXT1__: only the string and memory functions. */
#ifndef __SAFEC_ERRNO_T
#define __SAFEC_ERRNO_T
typedef int errno_t;
#endif
#ifndef _RSIZE_T
#define _RSIZE_T
typedef size_t rsize_t;
#endif

/* libsafec exports most of them only as _NAME_s_chk, with an extra
   object size argument. Pass unknown: the runtime checks only. */
#define __SAFEC_BOS_UNKNOWN ((size_t)-1)

#endif /* __SAFE_EXT1_H__ */
