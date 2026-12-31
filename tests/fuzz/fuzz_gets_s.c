/* libFuzzer harness for gets_s on stdin reopened to a file with fuzzed
   lines, see fuzz.h. Lines up to dmax-1 chars are read without the newline,
   longer lines are discarded up to the newline with ESNOSPC (C11
   K.3.5.4.1), at the end of the input it returns NULL.
   SPDX-License-Identifier: MIT */
#include "fuzz.h"
#include <unistd.h>

static char dir[64], path[96];

static void cleanup(void) {
    if (path[0])
        unlink(path);
    if (dir[0])
        rmdir(dir);
}

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    fuzz_in in = {data, size};
    size_t n = fuzz_size(&in, FUZZ_MAX_SIZE), pos = 0, i;
    unsigned calls = 1 + fuzz_op(&in, 4);
    char *text = (char *)malloc(n ? n : 1);
    char rest[FUZZ_MAX_SIZE + 1];
    FILE *o;

    fuzz_init();
    if (!text)
        abort();
    for (i = 0; i < n; i++) {
        uint8_t b = fuzz_u8(&in);
        text[i] = b < 0x30 ? '\n' : b < 0x38 ? '\0' : "abc xyz\t"[b & 7];
    }
    if (!dir[0]) {
        strcpy(dir, "/tmp/safec-fuzz-gets-XXXXXX");
        if (!mkdtemp(dir))
            abort();
        snprintf(path, sizeof(path), "%s/in", dir);
        atexit(cleanup);
    }
    o = fopen(path, "wb");
    if (!o || fwrite(text, 1, n, o) != n)
        abort();
    fclose(o);
    if (!freopen(path, "r", stdin))
        abort();

    while (calls--) {
        unsigned op = fuzz_op(&in, 16);
        size_t len = 0, dsz;
        rsize_t dmax;
        int valid, nl;
        char *buf, *orig, *r;
        errno_t err;

        while (pos + len < n && text[pos + len] != '\n')
            len++;
        nl = pos + len < n;
        switch (op) {
        case 0:
            dmax = 0;
            break;
        case 1:
            dmax = RSIZE_MAX_STR + 1;
            break;
        case 2: /* one too small */
            dmax = len ? len : 1;
            break;
        case 3: /* exact fit */
            dmax = len + 1;
            break;
        case 4:
            dmax = len + 2;
            break;
        case 5:
            dmax = 1;
            break;
        default:
            dmax = 1 + fuzz_index(&in, FUZZ_MAX_SIZE + 1);
            break;
        }
        valid = dmax && dmax <= RSIZE_MAX_STR;
        dsz = valid ? dmax + fuzz_op(&in, 3) : 1 + fuzz_index(&in, 16);
        buf = (char *)fuzz_mem(&in, dsz);
        orig = (char *)fuzz_dup(buf, dsz);

        errno = 0;
        if (op == 6) {
            char *np = NULL; /* not a constant: no compile-time check */
            r = gets_s(np, dmax);
            FUZZ_ASSERT(!r);
            FUZZ_ASSERT(errno == ESNULLP);
            free(orig);
            free(buf);
            continue;
        }
        r = gets_s(buf, dmax);
        err = errno;

        if (!valid) {
            FUZZ_ASSERT(!r);
            FUZZ_ASSERT(err == (dmax ? ESLEMAX : ESZEROL));
            FUZZ_ASSERT(!memcmp(buf, orig, dsz));
        } else if (pos == n) {
            /* EOF before any char */
            FUZZ_ASSERT(!r);
            FUZZ_ASSERT(err == 0);
            FUZZ_ASSERT(buf[0] == '\0');
        } else if (len < dmax) {
            FUZZ_ASSERT(r == buf);
            FUZZ_ASSERT(err == 0);
            FUZZ_ASSERT(!memcmp(buf, text + pos, len));
            FUZZ_ASSERT(buf[len] == '\0');
#ifdef SAFECLIB_STR_NULL_SLACK
            for (i = len; i < dmax; i++)
                FUZZ_ASSERT(buf[i] == '\0');
#endif
            pos += len + nl;
        } else {
            /* too long: the line is discarded */
            FUZZ_ASSERT(!r);
            FUZZ_ASSERT(err == ESNOSPC);
            FUZZ_ASSERT(buf[0] == '\0');
#ifdef SAFECLIB_STR_NULL_SLACK
            for (i = 0; i < dmax; i++)
                FUZZ_ASSERT(buf[i] == '\0');
#endif
            pos += len + nl;
        }
        if (valid)
            FUZZ_ASSERT_UNCHANGED(orig, buf, dmax, dsz);
        free(orig);
        free(buf);
    }
    /* nothing more was read */
    i = fread(rest, 1, sizeof(rest), stdin);
    FUZZ_ASSERT(i == n - pos);
    FUZZ_ASSERT(!memcmp(rest, text + pos, i));
    free(text);
    return 0;
}
