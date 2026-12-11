/*------------------------------------------------------------------
 * wprintf_private.h
 *
 * December 2026, Reini Urban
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

#ifndef __WPRINTF_PRIVATE_H__
#define __WPRINTF_PRIVATE_H__

/* The wide *printf_s functions hand the format over to the libc, so a %n
 * in any form must be found beforehand.
 * Walks each conversion specification and skips everything a libc accepts
 * between the '%' and the conversion specifier: flags, width, precision,
 * '*', the positional N$ and the length modifiers (also the glibc I and Z,
 * the msvcrt I64, I32 and w, the C23 wN and wfN, and the BSD vector v with
 * its separators).
 * Only a "%%" is consumed as a whole. Any other specifier is left for the
 * next round, so that a libc which gives up on an unknown specification
 * earlier than this walker cannot be led to a following %n.
 * Returns 1 if fmt contains a %n conversion, else 0.
 */
static inline int safec_wfmt_has_n(const wchar_t *fmt) {
    while (*fmt) {
        if (*fmt++ != L'%')
            continue;
        if (*fmt == L'%') {
            fmt++;
            continue;
        }
        for (;; fmt++) {
            switch (*fmt) {
            case L'-':
            case L'+':
            case L' ':
            case L'#':
            case L'\'':
            case L'*':
            case L'.':
            case L'$':
            case L'0':
            case L'1':
            case L'2':
            case L'3':
            case L'4':
            case L'5':
            case L'6':
            case L'7':
            case L'8':
            case L'9':
            case L'h':
            case L'l':
            case L'L':
            case L'q':
            case L'j':
            case L'z':
            case L'Z':
            case L't':
            case L'I':
            case L'v':
            case L',':
            case L';':
            case L':':
            case L'_':
                continue;
            case L'w':
                if (fmt[1] == L'f')
                    fmt++;
                continue;
            default:
                break;
            }
            break;
        }
        if (*fmt == L'n')
            return 1;
    }
    return 0;
}

#endif /* __WPRINTF_PRIVATE_H__ */
