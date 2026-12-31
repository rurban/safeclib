/* libFuzzer harness for fopen_s with fuzzed modes and names in a private
   temp. directory, compared with fopen in a second one, see fuzz_fopen.h.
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
        char mode[8], p0[96], p1[96];
        FILE *s = (FILE *)(void *)&junk, *l;
        errno_t rc, lerr;

        fo_mode(&in, mode, sizeof(mode));
        fo_name(pick, 0, p0, sizeof(p0));
        fo_name(pick, 1, p1, sizeof(p1));
        switch (op) {
        case 0:
            FUZZ_ASSERT(fopen_s(NULL, p0, mode) == ESNULLP);
            continue;
        case 1:
            FUZZ_ASSERT(fopen_s(&s, NULL, mode) == ESNULLP);
            FUZZ_ASSERT(!s);
            continue;
        case 2:
            FUZZ_ASSERT(fopen_s(&s, p0, NULL) == ESNULLP);
            FUZZ_ASSERT(!s);
            continue;
        default:
            break;
        }
        errno = 0;
        l = fopen(p1, mode);
        lerr = errno;
        rc = fopen_s(&s, p0, mode);
        if (l) {
            FUZZ_ASSERT(rc == EOK);
            FUZZ_ASSERT(s && s != (FILE *)(void *)&junk);
            fo_use(&in, s, l);
            fclose(s);
            fclose(l);
        } else {
            FUZZ_ASSERT(rc == lerr);
            FUZZ_ASSERT(rc != EOK);
            FUZZ_ASSERT(!s);
        }
        fo_same(pick);
    }
    return 0;
}
