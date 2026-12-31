/* libFuzzer harness for strremovews_s, see fuzz.h. dest lies after some
   whitespace in its allocation, which must not be touched.
   SPDX-License-Identifier: MIT */
#include "fuzz.h"

#define PRE 4

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
#ifndef SAFECLIB_DISABLE_EXTENSIONS
    fuzz_in in = {data, size};
    size_t dsz = fuzz_size(&in, FUZZ_MAX_SIZE);
    size_t pre = fuzz_size(&in, PRE);
    rsize_t dmax = fuzz_dmax(&in, dsz, RSIZE_MAX_STR);
    unsigned mode = fuzz_op(&in, 8);
    int ws = fuzz_bool(&in);
    char *buf = fuzz_str(&in, pre + dsz, fuzz_bool(&in));
    char *orig;
    char *dest = buf + pre;
    size_t i;
    errno_t rc;

    fuzz_init();
    for (i = 0; i < pre; i++)
        buf[i] = (buf[i] & 1) ? '\t' : ' ';
    if (ws) {
        /* mostly whitespace, else a char, NULs stay */
        static const char alpha[] = "   \t\t a";
        for (i = pre; i < pre + dsz; i++)
            if (buf[i])
                buf[i] = alpha[(uint8_t)buf[i] % (sizeof(alpha) - 1)];
    }
    orig = fuzz_dup(buf, pre + dsz);
    if (mode == 0)
        dest = NULL;

    rc = strremovews_s(dest, dmax);

    if (!dest) {
        FUZZ_ASSERT(rc == ESNULLP);
        FUZZ_ASSERT_UNCHANGED(orig, buf, 0, pre + dsz);
    } else if (dmax == 0) {
        FUZZ_ASSERT(rc == ESZEROL);
        FUZZ_ASSERT_UNCHANGED(orig, buf, 0, pre + dsz);
    } else if (dmax > RSIZE_MAX_STR) {
        FUZZ_ASSERT(rc == ESLEMAX);
        FUZZ_ASSERT_UNCHANGED(orig, buf, 0, pre + dsz);
    } else {
        const char *od = orig + pre;
        size_t len = strnlen(od, dmax);
        FUZZ_ASSERT_UNCHANGED(orig, buf, 0, pre);
        FUZZ_ASSERT_UNCHANGED(orig, buf, pre + dmax, pre + dsz);
        if (dmax == 1 || len == 0) {
            FUZZ_ASSERT(rc == EOK);
            FUZZ_ASSERT(dest[0] == '\0');
            FUZZ_ASSERT_UNCHANGED(orig, buf, pre + 1, pre + dmax);
        } else if (len == dmax) {
            FUZZ_ASSERT(rc == ESUNTERM);
            for (i = 0; i < dmax; i++)
                FUZZ_ASSERT(dest[i] == '\0');
        } else {
            /* the trimmed text at dest, the rest of the old text cleared */
            size_t lead = 0, end = len;
            FUZZ_ASSERT(rc == EOK);
            while (od[lead] == ' ' || od[lead] == '\t')
                lead++;
            while (end > lead && (od[end - 1] == ' ' || od[end - 1] == '\t'))
                end--;
            FUZZ_ASSERT(!memcmp(dest, od + lead, end - lead));
            for (i = end - lead; i <= len; i++)
                FUZZ_ASSERT(dest[i] == '\0');
            FUZZ_ASSERT_UNCHANGED(orig, buf, pre + len + 1, pre + dmax);
        }
    }

    free(orig);
    free(buf);
#else
    (void)data;
    (void)size;
#endif
    return 0;
}
