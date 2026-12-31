/* Helpers for the u8 string bounded model checker tests: an RFC 3629
 * UTF-8 validator independent of the library's u8_seqlen().
 *
 * Copyright (c) 2026 Reini Urban
 * SPDX-License-Identifier: MIT
 */
#ifndef VERIFY_U8A_H
#define VERIFY_U8A_H

/* length of the well-formed sequence at s with n bytes available (Unicode
   table 3-7), else 0 */
static int v_seqlen(const unsigned char *s, size_t n) {
    unsigned char c, lo = 0x80, hi = 0xbf;
    int len, i;
    if (!n)
        return 0;
    c = s[0];
    if (c < 0x80)
        return 1;
    if (c >= 0xc2 && c <= 0xdf)
        len = 2;
    else if (c >= 0xe0 && c <= 0xef) {
        len = 3;
        if (c == 0xe0)
            lo = 0xa0;
        else if (c == 0xed)
            hi = 0x9f;
    } else if (c >= 0xf0 && c <= 0xf4) {
        len = 4;
        if (c == 0xf0)
            lo = 0x90;
        else if (c == 0xf4)
            hi = 0x8f;
    } else
        return 0;
    if (n < (size_t)len)
        return 0;
    for (i = 1; i < len; i++) {
        if (s[i] < lo || s[i] > hi)
            return 0;
        lo = 0x80;
        hi = 0xbf;
    }
    return len;
}

/* declared sequence length of a lead byte (1-4), 0 for a continuation
   byte or 0xf8-0xff */
static int v_decl(unsigned char c) {
    return c < 0x80   ? 1
           : c < 0xc0 ? 0
           : c < 0xe0 ? 2
           : c < 0xf0 ? 3
           : c < 0xf8 ? 4
                      : 0;
}

#endif
