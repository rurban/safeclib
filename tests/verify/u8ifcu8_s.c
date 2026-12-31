/* u8ifcu8_s: the u8fcu8_s test on the char8i_t identifier variant. Needs
   VERIFY_UNWIND=3. */
#define FCU8_CALL(dest, dmax, src, slen, subp)                                 \
    u8ifcu8_s(dest, dmax, src, slen, subp)
#include "u8fcu8_s.c"
