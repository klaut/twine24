#pragma once
#include "../build/tables.h"
namespace mi {
using u32 = unsigned;
static_assert(sizeof(int) == 4 && sizeof(short) == 2, "32-bit words");
inline int limit(int n, int lo, int hi) { return n < lo ? lo : n > hi ? hi : n; }
inline int clip(int n) { return limit(n, -32767, 32767); }
inline int q31(int n) { return clip(n) * 65536; }
inline int mul(int a, int b) { return (a * b) >> 15; }
inline int percent(int v) { return (v * 20971) >> 6; }
inline int sinp(u32 phase) {
    u32 i = phase >> 23;
    return sine[i] + (((sine[i + 1] - sine[i]) * int((phase >> 8) & 32767)) >> 15);
}
inline int bin(u32 step) {
    // Nearest 32 Hz, 88.2 kHz phase increment.
    return limit(int((((step >> 16) * 22050u) + (1u << 18)) >> 19), 0, 1379);
}
} // namespace mi
