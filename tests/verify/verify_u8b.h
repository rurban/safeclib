/* Shared helpers for the u8 conversion verify tests: an RFC 3629 UTF-8
 * decoder and encoder independent of the library's.
 *
 * Copyright (c) 2026 Reini Urban
 * SPDX-License-Identifier: MIT
 */
#ifndef VERIFY_U8B_H
#define VERIFY_U8B_H

/* Decodes the well-formed UTF-8 sequence at s, of which n bytes are
   available, into *cpp. Returns its length 1-4, or 0 if illegal. */
static int u8b_dec(const unsigned char *s, size_t n, uint32_t *cpp) {
    const unsigned char c = s[0];
    uint32_t cp;
    int len, i;

    if (!n)
        return 0;
    if (c < 0x80) {
        *cpp = c;
        return 1;
    }
    if (c >= 0xc2 && c <= 0xdf) {
        len = 2;
        cp = c & 0x1f;
    } else if (c >= 0xe0 && c <= 0xef) {
        len = 3;
        cp = c & 0x0f;
    } else if (c >= 0xf0 && c <= 0xf4) {
        len = 4;
        cp = c & 0x07;
    } else {
        return 0;
    }
    if (n < (size_t)len)
        return 0;
    for (i = 1; i < len; i++) {
        if ((s[i] & 0xc0) != 0x80)
            return 0;
        cp = (cp << 6) | (s[i] & 0x3f);
    }
    if ((len == 3 && cp < 0x800) || (len == 4 && cp < 0x10000) ||
        (cp >= 0xd800 && cp <= 0xdfff) || cp > 0x10ffff)
        return 0;
    *cpp = cp;
    return len;
}

/* the UTF-8 length of cp, 0 for a surrogate half or beyond U+10FFFF */
static int u8b_cplen(uint32_t cp) {
    if (cp < 0x80)
        return 1;
    if (cp < 0x800)
        return 2;
    if (cp >= 0xd800 && cp <= 0xdfff)
        return 0;
    if (cp < 0x10000)
        return 3;
    if (cp <= 0x10ffff)
        return 4;
    return 0;
}

/* the byte i of the UTF-8 encoding of the valid cp */
static unsigned char u8b_byte(uint32_t cp, int i) {
    const int len = u8b_cplen(cp);
    static const unsigned char lead[5] = {0, 0, 0xc0, 0xe0, 0xf0};
    if (len == 1)
        return (unsigned char)cp;
    if (i == 0)
        return (unsigned char)(lead[len] | (cp >> (6 * (len - 1))));
    return (unsigned char)(0x80 | ((cp >> (6 * (len - 1 - i))) & 0x3f));
}

#endif
