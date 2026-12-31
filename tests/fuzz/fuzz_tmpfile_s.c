/* libFuzzer harness for tmpfile_s: a new "wb+" file, which reads back what
   was written, until TMP_MAX_S files were created, see fuzz.h.
   SPDX-License-Identifier: MIT */
#include "fuzz.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    fuzz_in in = {data, size};
    static unsigned long count;
    static int junk;
    FILE *f = (FILE *)(void *)&junk;
    char buf[FUZZ_MAX_SIZE], back[FUZZ_MAX_SIZE + 1];
    size_t n, i;
    errno_t rc;

    fuzz_init();
    if (fuzz_op(&in, 8) == 0) {
        FUZZ_ASSERT(tmpfile_s(NULL) == ESNULLP);
        return 0;
    }
    rc = tmpfile_s(&f);
    if (++count > TMP_MAX_S) {
        FUZZ_ASSERT(rc == ESLEMAX);
        FUZZ_ASSERT(!f);
        return 0;
    }
    FUZZ_ASSERT(rc == EOK);
    FUZZ_ASSERT(f && f != (FILE *)(void *)&junk);
    n = fuzz_size(&in, sizeof(buf));
    for (i = 0; i < n; i++)
        buf[i] = (char)fuzz_u8(&in);
    FUZZ_ASSERT(fwrite(buf, 1, n, f) == n);
    rewind(f);
    FUZZ_ASSERT(fread(back, 1, sizeof(back), f) == n);
    FUZZ_ASSERT(!memcmp(buf, back, n));
    fclose(f);
    return 0;
}
