/*------------------------------------------------------------------
 * safe_ext1.h -- Safe C Library
 *
 * C11 Annex K integration for libc header hooks, e.g. newlib
 * --enable-newlib-annex-k: <string.h> includes <string_s.h> when the
 * application defines __STDC_WANT_LIB_EXT1__ to 1, and so on for
 * errno.h, stdint.h, stdio.h, stdlib.h, time.h and wchar.h.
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

/* The safeclib headers include libc headers, which come back here via
   their hooks while a safeclib header is half-read. Its guard is then
   set, but it is completed by the outer inclusion.
   safe_types.h includes <stdio.h> before it defines rsize_t: skip that
   nested inclusion, nothing can be declared yet. RSIZE_MAX is defined
   once safe_types.h has its types. */
#if !defined(__SAFE_EXT1_H__) &&                                               \
    (!defined(__SAFE_TYPES_H__) || defined(RSIZE_MAX))
#define __SAFE_EXT1_H__

#include "safe_types.h"
#include "safe_compile.h"
/* not safec.h, which may be the half-read one */
#include "safe_str_lib.h"
#include "safe_mem_lib.h"
#include "safe_lib.h"

#ifdef __cplusplus
extern "C" {
#endif

/* C11 K.2: the implementation defines it with Annex K. */
#ifndef __STDC_LIB_EXT1__
#define __STDC_LIB_EXT1__ 201112L
#endif

/* again, their header may be the half-read one */
EXTERN constraint_handler_t
set_str_constraint_handler_s(constraint_handler_t handler);
EXTERN constraint_handler_t
set_mem_constraint_handler_s(constraint_handler_t handler);

/* C11 K.3.6.1.1: one handler for all functions. safeclib keeps one for
   the string and one for the memory functions: set both. */
static inline constraint_handler_t
set_constraint_handler_s(constraint_handler_t handler) {
    (void)set_mem_constraint_handler_s(handler);
    return set_str_constraint_handler_s(handler);
}

#ifdef __cplusplus
}
#endif

#endif /* __SAFE_EXT1_H__ */
