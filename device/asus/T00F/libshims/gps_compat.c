#include <stdint.h>

static uint64_t umod64(uint64_t n, uint64_t d) {
    if (d == 0) {
        return 0;
    }
    if (n < d) {
        return n;
    }
    int shift = __builtin_clzll(d) - __builtin_clzll(n);
    d <<= shift;
    for (int i = 0; i <= shift; ++i) {
        if (n >= d) {
            n -= d;
        }
        d >>= 1;
    }
    return n;
}

/*
 * Legacy Lollipop /system/bin/gpsd imports libgcc's __moddi3 on 32-bit x86,
 * which is no longer exported by Android 11 runtime libraries.
 */
__attribute__((visibility("default")))
int64_t __moddi3(int64_t a, int64_t b) {
    int neg = a < 0;
    uint64_t ua = neg ? (uint64_t)(-(a + 1)) + 1ULL : (uint64_t)a;
    uint64_t ub = (b < 0) ? (uint64_t)(-(b + 1)) + 1ULL : (uint64_t)b;
    uint64_t r = umod64(ua, ub);
    return neg ? -(int64_t)r : (int64_t)r;
}
