#pragma once
// The freestanding Blackfin toolchain emits these calls even for some
// constant divisors. Use the pack's integer routine. No runtime library
// or host imports are required. All display divisors are nonzero.
#ifdef __bfin__
static unsigned visualMagnitude(int x) { return x < 0 ? 0u - unsigned(x) : unsigned(x); }
extern "C" int visualDivide(int, int) asm("___divsi3");
extern "C" int visualDivide(int a, int b) {
    unsigned q = twine24::Voice::divide(visualMagnitude(a), visualMagnitude(b));
    return int((a ^ b) < 0 ? 0u - q : q);
}
extern "C" int visualRemainder(int, int) asm("___modsi3");
extern "C" int visualRemainder(int a, int b) {
    return int(unsigned(a) - unsigned(visualDivide(a, b)) * unsigned(b));
}
#endif
