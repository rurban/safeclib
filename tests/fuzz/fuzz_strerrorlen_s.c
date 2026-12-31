/* libFuzzer harness for strerrorlen_s, see fuzz.h.
   SPDX-License-Identifier: MIT */
#include "fuzz_strcore.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    fuzz_in in = {data, size};
    errno_t errnum = fuzz_errnum(&in);
    size_t len;

    fuzz_init();
    len = strerrorlen_s(errnum);
    FUZZ_ASSERT(len == strlen(fuzz_errmsg(errnum)));
    return 0;
}
