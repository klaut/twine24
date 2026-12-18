// Retain the 48 kHz clock and 12-frame control boundaries in the physical
// and noise models. Carry any unconsumed frames into the next Field block.
static int nativeGate(int x, int *d) {
    int feed = 4986 * x;
    int y = (feed + d[0] + 8192) >> 14;
    d[0] = 2 * feed - 4921 * y + d[1];
    d[1] = feed + 1360 * y;
    return y + ((x - y) >> 3);
}
// Divide (pitch >> 5) by five in base 8192. The reciprocal is exact
// on both 16-bit partial dividends, including the carried remainder.
static u32 nativePitch(u32 pitch) {
    u32 upper = pitch >> 18;
    u32 high = (upper * 52429u) >> 18;
    u32 low = ((upper - 5 * high) << 13) + ((pitch >> 5) & 8191);
    u32 q = (high << 13) + ((low * 52429u) >> 18);
    return q * 147 + (((pitch - q * 160) * 60211u) >> 16);
}
template <int bits>
static __attribute__((noinline)) void gateBlock(int *__restrict samples, int count,
                                                int *__restrict state) {
#ifdef __bfin__
    int d0 = state[0], d1 = state[1];
    // noiseLimit caps magnitude at ceil(131071 * 13107 / 16384)
    // before the two-bit shift. Particle AUX sums at most six
    // full-scale impulses before the three-bit shift. Both fit Q15.
    // The lowpass impulse response has absolute sum below 1.04
    // (including the geometric tail). Its rounded output fits a
    // signed halfword, so both feedback products can issue together.
    d0 += 8192;
    asm volatile("R4 = 4986 (X);\n\t"
                 "LSETUP(1f,2f) LC0 = %3;\n\t"
                 "1: R0 = [%0]; R0 >>>= %4; R1 = R0.L * R4.L (IS);\n\t"
                 "R2 = R1 + %1; R2 >>>= 14; %1 = R1 + R1; %1 = %1 + %2;\n\t"
                 "R0 = R0 - R2; R0 >>>= 3; R0 = R0 + R2; R3 = R2.L * %5.H, R2 = R2.L * %5.L (IS);\n\t"
                 "%1 = %1 + R3; R3 = 8192 (X); %1 = %1 + R3; %2 = R1 + R2;\n\t"
                 "R0 <<= %4; 2: [%0++] = R0;"
                 : "+&a"(samples), "+&d"(d0), "+&d"(d1)
                 : "a"(count), "i"(bits), "d"((unsigned(-4921) << 16) | 1360u)
                 : "R0", "R1", "R2", "R3", "R4", "LC0", "LT0", "LB0", "ASTAT", "memory");
    state[0] = d0 - 8192;
    state[1] = d1;
#else
    for (int i = 0; i < count; i++)
        samples[i] = nativeGate(clip(samples[i] >> bits), state) * (1 << bits);
#endif
}
__attribute__((noinline)) void renderNative() {
    if (hit) {
        srcPhase = carry = 0;
        for (int i = 0; i < 16; ++i)
#ifdef __bfin__
            stereoFir[i] = 0;
#else
            fir.main[i] = fir.aux[i] = 0;
#endif
    }
    int need = 69 + (srcPhase >= 50);
    frames = need - carry > 60 ? 72 : 60;
    // 147/160 without a wide product.
    u32 original = f;
    f = nativePitch(original);
    generate();
    f = original;
    if (id == 17 || id == 18) {
        gateBlock<2>(a, frames, lpg[0]);
        gateBlock<3>(b, frames, lpg[1]);
    }
    for (int i = 0; i < frames; ++i) {
        int x = a[i], y = b[i];
#ifdef __bfin__
        stereoFir[16 + carry + i] = (u32(clip(x)) & 65535u) | (u32(clip(y)) << 16);
#else
        fir.main[16 + carry + i] = clip(x);
        fir.aux[16 + carry + i] = clip(y);
#endif
    }
    int index = 0, phase = srcPhase;
#ifdef __bfin__
    // FIR phase advances by 13/147 on top of one source frame.
    // Stream the coefficient pairs on the second bus. Keep I0 linear
    // for these reads and restore the caller's length register after use.
    // Store the coefficient row address directly and step in bytes.
    // On wrap advance the input by one extra sample.
    const u32 *data = stereoFir;
    u32 row = u32(native_fir) + u32(phase) * 32;
    const u32 end = u32(native_fir) + 147 * 32;
    int *mainDst = a, *auxDst = b;
    asm volatile("R0 = L0; I1 = R0; R0 = 0; L0 = R0;\n\t"
                 "R4 = 8192 (X); R5 = 416 (X); R6 = 32767 (X); R7 = -32767 (X);\n\t"
                 "LSETUP(1f,2f) LC0 = %5;\n\t"
                 "1: I0 = %0;\n\t"
                 "A0 = R4; A1 = R4;\n\t"
                 "R2 = [%1++]; R3 = [I0++];\n\t"
                 ".rept 7\n\t"
                 "A1 += R2.H * R3.L, A0 += R2.L * R3.L (IS) || R2 = [%1++];\n\t"
                 "A1 += R2.H * R3.H, A0 += R2.L * R3.H (IS) || R2 = [%1++] || R3 = [I0++];\n\t"
                 ".endr\n\t"
                 "A1 += R2.H * R3.L, A0 += R2.L * R3.L (IS) || R2 = [%1++];\n\t"
                 "R3 = (A1 += R2.H * R3.H), R2 = (A0 += R2.L * R3.H) (IS);\n\t"
                 "%1 += -60; %0 = %0 + R5; R0 = %4; CC = %0 < R0 (IU); IF CC JUMP 3f (BP);\n\t"
                 "R0 = 4704 (X); %0 = %0 - R0; %1 += 4;\n\t"
                 "3: R2 >>>= 14; R3 >>>= 14; R2 = min(R2,R6); R3 = min(R3,R6);\n\t"
                 "R2 = max(R2,R7); R3 = max(R3,R7) || [%2++] = R2;\n\t"
                 "2: [%3++] = R3; R0 = I1; L0 = R0;"
                 : "+&d"(row), "+&a"(data), "+&a"(mainDst), "+&a"(auxDst)
                 : "a"(end), "a"(N)
                 : "R0", "R2", "R3", "R4", "R5", "R6", "R7", "I0", "I1", "A0", "A1", "CC",
                   "LC0", "LB0", "LT0", "ASTAT", "memory");
    phase = int((row - u32(native_fir)) >> 5);
    index = data - stereoFir;
#else
    for (int i = 0; i < N; ++i) {
        const short *coef = native_fir + 16 * phase;
        int x = 8192, y = 8192;
        for (int j = 0; j < 16; ++j) {
            x += fir.main[index + j] * coef[j];
            y += fir.aux[index + j] * coef[j];
        }
        a[i] = clip(x >> 14);
        b[i] = clip(y >> 14);
        phase += 13;
        ++index;
        if (phase >= 147) {
            phase -= 147;
            ++index;
        }
    }
#endif
    srcPhase = phase;
    carry += frames - index;
    for (int i = 0; i < 16 + carry; ++i) {
#ifdef __bfin__
        stereoFir[i] = stereoFir[index + i];
#else
        fir.main[i] = fir.main[index + i];
        fir.aux[i] = fir.aux[index + i];
#endif
    }
}
static u32 warp(u32 freq, const int *curve) {
    int i = limit(freq >> 21, 0, 1023);
    int frac = (freq >> 11) & 1023;
    return u32(curve[i] + (((curve[i + 1] - curve[i]) * frac) >> 10)) << 2;
}
// Keep the tiny loss term independent of coefficient table rounding at high Q.
static void tuneNative(Svf &v, u32 freq, int damp) {
    v.tune(freq, damp);
    if (freq < 0x40000000u) {
        v.g2h = interp(native_tan, freq >> 21, (freq >> 6) & 32767);
        v.h = -1 - damp;
        return;
    }
    v.h = limit(32768 - v.g2h - ((v.gh * damp + 8192) >> 14), 0, 32768);
}
// Use the two trapezoidal integrator updates for low frequencies.
// Preserve their remainders so Q does not depend on rounding the tiny
// g^2 coefficient. A negative h marks this coefficient layout.
static int integrate(Svf &v, int diff, int kick = 0) {
    int residual = diff - mul(v.g2h, v.band) - (((-1 - v.h) * v.band) >> 14);
    int dp = v.gh * limit(residual, -65535, 65535) + v.residueBand;
    v.residueBand = dp & 16383;
    int change = (dp >> 14) + kick * 2;
    int bp = clip(v.band + (change >> 1));
    v.band = clip(v.band + change);
    int dl = v.g2h * bp + v.residueLow;
    v.residueLow = dl & 16383;
    v.low = clip(v.low + (dl >> 14));
    return bp;
}
static int bandNative(Svf &v, int x) {
    int diff = x - v.low;
    if (v.h < 0)
        return integrate(v, diff);
    int dp = ((diff * v.gh + 16384) >> 15) - (((32768 - v.h) * v.band + 16384) >> 15);
    int dl = ((diff * v.g2h + 16384) >> 15) + ((v.gh * v.band + 16384) >> 15);
    int band = v.band + dp;
    v.low = clip(v.low + 2 * dl);
    v.band = clip(band + dp);
    return clip(band);
}
static int lowNative(Svf &v, int x) {
    int previous = v.low;
    bandNative(v, x);
    return (v.low + previous) >> 1;
}

// With no further excitation, the ideal trapezoidal resonator is
// non-expansive. Bound coefficient and rounding errors over at most
// 72 frames before using the shorter kernel (derivation in CPU.md).
static bool boundedRing(const Svf &v, int count, int variation = 0) {
    int g = v.g2h, k = v.gh, d = ~v.h;
    if (count > 72 || u32(g) > 32767 || u32(d) > 16384 || u32(k) > 16384 ||
        mag(v.low) + mag(v.band) + variation > 11000)
        return false;
    int norm = 32768 + ((g * (g + 2 * d)) >> 15);
    return mag(2 * g - ((k * norm) >> 14)) <= 70;
}
#ifdef __bfin__
// Retain all 14 fractional bits of both integrators. The sign of
// the residual is folded into the coefficient for zero input.
// Once the Snare strike is gone, the shell is unforced too. Fold
// its gain into the resonator loop and stop loading two zero arrays.
template <bool sum, bool tail = false, bool first = false>
static inline void freeRing(Svf &v, int *out, int count, const int *drive = nullptr,
                            const int *bleed = nullptr, int gain = 0) {
    int l = v.low * 16384 + v.residueLow;
    int b = v.band * 16384 + v.residueBand;
    u32 coeff = u32(v.g2h) | (u32(~v.h) << 16);
    asm volatile("I1 = %9; R4 = %1 >>> 14; LSETUP(1f,2f) LC0 = %7;\n\t"
                 "1: R7 = R4.L * %5.H, R6 = R4.L * %5.L (IS);\n\t"
                 "R5 = %0 >>> 14; R7 >>>= 14; R6 >>>= 15;\n\t"
                 "R5 = R5 + R7;\n\t"
                 ".if %10\n\tR5 = R5 + R6;\n\t.else\n\t"
                 "R5 = R5 + R6 (NS) || R7 = [%3++]; R5 = R5 - R7;\n\t.endif\n\t"
                 "R5 *= %6; %1 = %1 + R5;\n\t"
                 "R6 = %1 >>> 14; R4 = R4 + R6; R4 >>>= 1;\n\t"
                 ".if %8\n\t"
                 "R5 = R4.L * %5.L (IS) || R7 = [%2]; R4 = R4 + R7; %0 = %0 + R5;\n\t"
                 ".elseif %10\n\t"
                 "R5 = R4.L * %5.L (IS); R7 = I1; %0 = %0 + R5; R4 *= R7;\n\t"
                 ".if %11\n\tR4 >>>= 10;\n\t.else\n\t"
                 "R4 = R4 >>> 10 || R7 = [%2]; R4 = R4 + R7;\n\t.endif\n\t"
                 ".else\n\t"
                 "R5 = R4.L * %5.L (IS) || R7 = [%4++]; R4 = R4 + R7;\n\t"
                 "%0 = %0 + R5; R7 = I1; R4 *= R7; R4 = R4 >>> 10 || R7 = [%2]; R4 = R4 + R7;\n\t"
                 ".endif\n\t"
                 "2: R4 = R6 >>> 0 || [%2++] = R4;"
                 : "+&d"(l), "+&d"(b), "+&a"(out), "+&a"(drive), "+&a"(bleed)
                 : "d"(coeff), "d"(-v.gh), "a"(count), "i"(sum ? 1 : 0), "a"(gain),
                   "i"((sum || tail) ? 1 : 0), "i"(first ? 1 : 0)
                 : "I1", "R4", "R5", "R6", "R7", "LC0", "LT0", "LB0", "ASTAT", "memory");
    v.low = l >> 14;
    v.band = b >> 14;
    v.residueLow = l & 16383;
    v.residueBand = b & 16383;
}
// Above the tangent range the filter has no fractional residues.
// Split off the integer band term before rounding, so -h fits in a
// signed lane even when 32768-h would not. Diff stays full-width.
template <bool low> static inline void highSpan(Svf &v, int *out, int count, const int *input) {
    int l = v.low, b = v.band;
    u32 coeff = (unsigned(-v.h) & 65535u) | (unsigned(v.gh) << 16);
    asm volatile("R7 = 32767 (X); I0 = R7; R7 = -R7; I1 = R7;\n\t"
                 "LSETUP(1f,2f) LC0 = %7;\n\t"
                 "1: R4 = [%3++]; R4 = R4 - %0; R5 = %4 >>> 16; R5 *= R4; R4 *= %5;\n\t"
                 "R6 = %6 (X); R5 = R5 + R6; R4 = R4 + R6; R5 >>>= 15; R4 >>>= 15;\n\t"
                 "R6 <<= 1; A1 = R6; A0 = R6;\n\t"
                 "R6.H = (A1 += %1.L * %4.H), R6.L = (A0 += %1.L * %4.L) (T);\n\t"
                 "R7 = R6.L (X); R6 >>>= 16; R5 = R5 - R7; R4 = R4 + R6;\n\t"
                 "R7 = I0; R6 = I1; R4 <<= 1; R4 = %0 + R4;\n\t"
                 "R4 = min(R4,R7); R4 = max(R4,R6);\n\t"
                 ".if %8\n\t"
                 "%0 = %0 + R4; %0 >>>= 1; [%2++] = %0;\n\t"
                 ".else\n\t"
                 "%0 = min(R5,R7); %0 = max(%0,R6); [%2++] = %0;\n\t"
                 ".endif\n\t"
                 "%0 = R4; R5 <<= 1; %1 = R5 - %1; %1 = min(%1,R7); 2: %1 = max(%1,R6);"
                 : "+&d"(l), "+&d"(b), "+&a"(out), "+&a"(input)
                 : "d"(coeff), "d"(v.g2h), "i"(16384), "a"(count), "i"(low ? 1 : 0)
                 : "R4", "R5", "R6", "R7", "A0", "A1", "LC0", "LT0", "LB0", "ASTAT", "I0", "I1",
                   "memory");
    v.low = l;
    v.band = b;
}
#endif
// A ring interval adds to a running sum. A driven interval replaces
// its destination with the bandpass or the lowpass. Input and output
// can coincide. Pluck and particle use 32768 damping. In the Blackfin
// loop, labels 3 and 4 handle clipping, retaining the residue. Label 1
// resumes the low integrator and 2 finishes the sample. The signed
// halfword products and arithmetic shifts match integrate() above.
enum class Span { Ring, Band, Pluck, Particle, Wire, Noise };
template <Span mode>
static __attribute__((noinline)) void filterSpan(Svf &v, int *out, int count, const int *input,
                                                 int *historyLow = nullptr) {
    constexpr bool add = mode == Span::Ring, clamp = mode == Span::Particle;
    constexpr bool low = clamp || mode == Span::Pluck || mode == Span::Wire;
    constexpr bool saveLow = mode == Span::Noise;
#ifdef __bfin__
    if ((mode == Span::Band || mode == Span::Wire) && v.h >= 0 && count) {
        highSpan<low>(v, out, count, input);
        return;
    }
    if (add && boundedRing(v, count)) {
        if (count)
            freeRing<true>(v, out, count);
        return;
    }
    // Keep the two Q14 integrators and their residues in two words.
    // Each product uses a signed half. Use the scalar path for higher damping.
    constexpr bool fixedDamping = clamp || mode == Span::Pluck;
    if (add || fixedDamping || (v.h < 0 && (~v.h) <= 32767)) {
        int l = v.low * 16384 + v.residueLow, b = v.band * 16384 + v.residueBand;
        u32 packed = u32(v.g2h) | (u32(~v.h) << 16);
        // Ring input is zero. Move its sign to the coefficient
        // because the residual clamp is symmetric.
        int gh = add ? -v.gh : v.gh;
        if (!count)
            return;
        asm volatile("JUMP 5f;\n\t"
                     "3: R7 = -R5; R4 = min(R4,R5); R4 = max(R4,R7);\n\t"
                     "R6 = min(R6,R5); R6 = max(R6,R7); R7 = 16383 (X);\n\t"
                     "%1 = %1 & R7; R6 <<= 14; %1 = %1 + R6; JUMP 1f;\n\t"
                     "4: R4 = -R5; R6 = min(R6,R5); R6 = max(R6,R4); R4 = 16383 (X);\n\t"
                     "%0 = %0 & R4; R6 <<= 14; %0 = %0 + R6; JUMP 2f;\n\t"
                     "5: R4 = %1 >>> 14; LSETUP (6f, 7f) LC0 = %8;\n\t"
                     "6: "
                     "R5 = %0 >>> 14;\n\t"
                     ".if %12\n\t [%6++] = R5;\n\t.endif\n\t"
                     ".if %11\n\t"
                     "R6 = R4.L * %2.L (IS); R7 = R4 + R4;\n\t"
                     ".else\n\t"
                     "R7 = R4.L * %2.H, R6 = R4.L * %2.L (IS); R7 >>>= 14;\n\t"
                     ".endif\n\t"
                     "R6 >>>= 15; R5 = R5 + R6;\n\t"
                     ".if %7\n\t"
                     "R5 = R5 + R7;\n\t"
                     ".else\n\t"
                     "R5 = R5 + R7 (NS) || R6 = [%5++];\n\t"
                     ".if %10\n\t"
                     "R7 = 32767 (X); R6 = min(R6,R7); R7 = -R7; R6 = max(R6,R7);\n\t"
                     ".endif\n\t"
                     "R5 = R6 - R5;\n\t"
                     ".endif\n\t"
                     "R6 = 65535 (Z); R5 = min(R5,R6); R6 = -R6; R5 = max(R5,R6);\n\t"
                     "R5 *= %3; %1 = %1 + R5; R6 = %1 >>> 14;\n\t"
                     "R4 = R4 + R6; R7 = abs R6; R5 = 32767 (X); R4 >>>= 1;\n\t"
                     "CC = R5 < R7; IF CC JUMP 3b;\n\t"
                     ".if %7\n\t"
                     "1: R6 = R4.L * %2.L (IS) || R7 = [%4];\n\t"
                     ".else\n\t"
                     "1: R6 = R4.L * %2.L (IS);\n\t"
                     ".endif\n\t"
                     ".if %9\n\t"
                     "R7 = %0 >>> 14; %0 = %0 + R6; R6 = %0 >>> 14; R4 = abs R6;\n\t"
                     "CC = R5 < R4; IF CC JUMP 4b;\n\t"
                     "2: R6 = %0 >>> 14; R7 = R7 + R6; R7 >>>= 1;\n\t"
                     "7: R4 = %1 >>> 14 || [%4++] = R7;\n\t"
                     ".else\n\t"
                     "%0 = %0 + R6;\n\t"
                     ".if %7\n\t"
                     "R4 = R7 + R4;\n\t"
                     ".endif\n\t"
                     "R6 = %0 >>> 14; R7 = abs R6 || [%4++] = R4;\n\t"
                     "CC = R5 < R7; IF CC JUMP 4b;\n\t"
                     "2: 7: R4 = %1 >>> 14;\n\t"
                     ".endif\n\t"
                     : "+&d"(l), "+&d"(b), "+&d"(packed), "+&d"(gh), "+&a"(out), "+&a"(input),
                       "+&a"(historyLow)
                     : "i"(add ? 1 : 0), "a"(count), "i"(low ? 1 : 0), "i"(clamp ? 1 : 0),
                       "i"(fixedDamping ? 1 : 0), "i"(saveLow ? 1 : 0)
                     : "R4", "R5", "R6", "R7", "ASTAT", "CC", "LC0", "LT0", "LB0", "memory");
        v.low = l >> 14;
        v.band = b >> 14;
        v.residueLow = l & 16383;
        v.residueBand = b & 16383;
        return;
    }
#endif
    for (int i = 0; i < count; i++) {
        if (saveLow)
            historyLow[i] = v.low;
        if (add)
            out[i] += integrate(v, -v.low);
        else if (low)
            out[i] = lowNative(v, clamp ? clip(input[i]) : input[i]);
        else
            out[i] = bandNative(v, input[i]);
    }
}
