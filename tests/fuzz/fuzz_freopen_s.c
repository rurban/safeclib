/* libFuzzer harness for freopen_s with fuzzed modes and names (or NULL) in
   a private temp. directory, compared with freopen in a second one, see
   fuzz_fopen.h.
   SPDX-License-Identifier: MIT */
#include "fuzz_fopen.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    fuzz_in in = {data, size};
    unsigned ops = 1 + fuzz_op(&in, 4);
    static int junk;

    fuzz_init();
    fo_init();
    fo_clean();
    while (ops--) {
        unsigned op = fuzz_op(&in, 16), pick = fo_pick(&in);
        char mode[8], p0[96], p1[96], b0[96], b1[96];
        FILE *s = (FILE *)(void *)&junk, *sb, *lb, *l;
        errno_t rc, lerr;

        fo_mode(&in, mode, sizeof(mode));
        fo_name(pick, 0, p0, sizeof(p0));
        fo_name(pick, 1, p1, sizeof(p1));
        /* the stream to reopen: on a, created if missing */
        sb = fopen(fo_name(0, 0, b0, sizeof(b0)), "a+");
        lb = fopen(fo_name(0, 1, b1, sizeof(b1)), "a+");
        if (!sb || !lb)
            abort();
        switch (op) {
        case 0:
            FUZZ_ASSERT(freopen_s(NULL, p0, mode, sb) == ESNULLP);
            break;
        case 1:
            FUZZ_ASSERT(freopen_s(&s, p0, NULL, sb) == ESNULLP);
            FUZZ_ASSERT(!s);
            break;
        case 2:
            FUZZ_ASSERT(freopen_s(&s, p0, mode, NULL) == ESNULLP);
            FUZZ_ASSERT(!s);
            break;
        default:
            break;
        }
        if (op <= 2) {
            /* not closed */
            fclose(sb);
            fclose(lb);
            continue;
        }
        errno = 0;
        l = freopen(op == 3 ? NULL : p1, mode, lb);
        lerr = errno;
        rc = freopen_s(&s, op == 3 ? NULL : p0, mode, sb);
        if (l) {
            FUZZ_ASSERT(rc == EOK);
            FUZZ_ASSERT(s == sb);
            fo_use(&in, s, l);
            fclose(s);
            fclose(l);
        } else {
            /* the stream is closed */
            FUZZ_ASSERT(rc == lerr);
            FUZZ_ASSERT(rc != EOK);
            FUZZ_ASSERT(!s);
        }
        fo_same(0);
        fo_same(pick);
    }
    return 0;
}
