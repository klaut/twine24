#pragma once
#include "common.h"
#include "../build/plaits_tables.h"
// Plaits for the Open Field voice API. Fixed-point adaptations, see NOTICES.md.
namespace twine24 {
using namespace mi;
constexpr int N = 64;
constexpr u32 top = 0x74000000u;
inline int mag(int x) { return x < 0 ? -x : x; }
inline int mix(int a, int b, int f) { return a + mul(b - a, f); }
inline int tri(u32 p) { return 32767 - 2 * int(((p >> 31) ? p : ~p) >> 16 & 32767); }
inline int saw(u32 p) { return int(p >> 16) - 32768; }
inline int square(u32 p) { return p >> 31 ? -32767 : 32767; }
inline int fast(u32 p) { return sine[p >> 23]; }
// Frames remaining in a sine-table bin, including the current one.
// For the chorus and diffuser steps (26844..642155), the reciprocal
// rounds down. A run may end early but cannot cross the boundary.
inline int sineRun(u32 phase, u32 step) {
    return 1 + int(((((~phase) & 0x7fffffu) >> 8) * ((1u << 31) / step)) >> 23);
}
inline int sq(int x) { return mul(x, x); }
inline int patch(int id, int h) { return (id - 2) * 32 + limit((h * 10695) >> 15, 0, 31); }
inline u32 scale(u32 f, u32 r) {
    // Q12 frequency ratio, saturating below Nyquist without a wide multiply.
    while (r > 8191) {
        if (f >= top / 2)
            return top;
        f *= 2;
        r >>= 1;
    }
    u32 a = (f >> 12) * r + (((f & 4095) * r) >> 12);
    return a > top ? top : a;
}
inline int bend(u32 phase, int m, const int *slopes, int unit) {
    int x = phase >> 17, k = mul(unit, percent(m));
    // distance from the nearer end, with independent rise and fall slopes
    int v = x < 16384 + k ? x * slopes[m * 2] : (32768 - x) * slopes[m * 2 + 1];
    return clip((v >> 11) - 32767);
}
inline int interp(const short *data, int index, int frac) {
    return mix(data[index], data[index + 1], frac);
}
inline int wave(int id, u32 phase) {
    return interp(waves + 129 * id, phase >> 25, (phase >> 10) & 32767);
}
#include "plaits/filter.h"
struct State {
    u32 ph[25], random, age, head;
    int v[52];
    Svf sv[8];
};
struct Voice {
    State s;
    // Snare-only offsets in the per-model state. A new hit clears both.
    enum { snareFade = 14, snareMuted = 15 };
    // Controls h, t, m use 0..100. H, T, M are their Q15 equivalents.
    int id, h, t, m, H, T, M, velocity;
    bool gate, hit;
    int left, right, arp, direction, dc[2];
    // Open LPG at colour 0.5, retuned from 48 to 44.1 kHz. Keep the
    // vactrol's full-level frequency response while Field owns the ADSR.
    int lpg[2][2];
    // Transposed direct form II. Carry the two unrounded sums so this has
    // exactly the same final Q14 rounding point as the four-history form.
    static int colour(int x, int *d) {
        int feed = 5790 * x;
        int y = (feed + d[0] + 8192) >> 14;
        d[0] = 2 * feed - 7526 * y + d[1];
        d[1] = feed + 748 * y;
        return clip(y + ((x - y) >> 3));
    }
    u32 f;
    int a[72], b[72];
    // FIR inputs are already clipped, so 16-bit storage is lossless.
#ifdef __bfin__
    u32 stereoFir[100];
#else
    struct {
        short main[100], aux[100];
    } fir;
#endif
    int frames, carry, srcPhase;
    // Only one model is active per voice. Speech, FM and snare can
    // borrow the delay memory. A model change resets all cursors.
    union {
        short history[8184];
        struct {
            int main[64], excite[64];
        } speechScratch;
        struct {
            int tmp[72], low[72], amps[72];
        } shell;
    };
    int noise() {
        s.random = s.random * 1664525u + 1013904223u;
        return saw(s.random);
    }
    short delay(int n) const { return s.head < u32(n) ? 0 : history[(s.head - u32(n)) & 4095]; }
    void write(int x) {
        history[s.head & 4095] = short(clip(x));
        ++s.head;
    }
    void clear() {
        for (int i = 0; i < N; ++i)
            a[i] = b[i] = 0;
    }
#include "plaits/oscillators.inc"
#include "plaits/dx.inc"
#include "plaits/tables.inc"
#include "plaits/speech.inc"
#include "plaits/native.inc"
#include "plaits/resonators.inc"
#include "plaits/drums.inc"

    __attribute__((noinline)) void generate() {
        switch (id) {
        case 0:
            filtered();
            break;
        case 1:
            phaseDistortion();
            break;
        case 2:
        case 3:
        case 4:
            sixOp();
            break;
        case 5:
            terrain();
            break;
        case 6:
        case 14:
            chord();
            break;
        case 7:
            chip();
            break;
        case 8:
            analog();
            break;
        case 9:
            shaping();
            break;
        case 10:
            fm();
            break;
        case 11:
            grain();
            break;
        case 12:
            additive();
            break;
        case 13:
            wavetable();
            break;
        case 15:
            speech();
            break;
        case 16:
            swarm();
            break;
        case 17:
            filteredNoise();
            break;
        case 18:
            particle();
            break;
        case 19:
            string();
            break;
        case 20:
            modal();
            break;
        case 21:
            kick();
            break;
        case 22:
            snare();
            break;
        case 23:
            hat();
            break;
        }
    }
    void block(int *out, u32 step, const int *p, bool start, bool fresh, bool end, int vel) {
        int next = limit(p[0], 1, 24) - 1;
        bool change = !fresh && id != next;
        hit = start || fresh || change;
        if (fresh)
            left = right = 0;
        if (fresh || change) {
            arp = 0;
            direction = 1;
        }
        if (hit)
            dc[0] = dc[1] = 0;
        if (hit) {
            for (auto &channel : lpg)
                for (int &z : channel)
                    z = 0;
            for (auto &v : s.ph)
                v = 0;
            for (auto &v : s.v)
                v = 0;
            for (auto &v : s.sv)
                v.low = v.band = v.residueLow = v.residueBand = 0;
            s.age = s.head = 0;
            // A new Field voice has a repeatable seed. Keep advancing the
            // stream across retriggers so repeated strikes vary naturally.
            if (fresh || change || !(next == 7 || next == 17 || next == 18 || next == 19 || next == 22))
                s.random = 0xa53121f7u ^ step;
            // A model change resets its DSP but does not press the key again.
            // Keep the gate closed for a voice already in the Field release.
            if (start || fresh)
                gate = true;
            velocity = limit(vel, 0, 127);
        }
        if (end)
            gate = false;
        id = next;
        h = limit(p[1], 0, 100);
        t = limit(p[2], 0, 100);
        m = limit(p[3], 0, 100);
        H = percent(h);
        T = percent(t);
        M = percent(m);
        f = scale(step >= top / 2 ? top : step * 2, speed[limit(p[6], 0, 48)] * 4);
        if (f < 100000)
            f = 100000;
        bool native = id == 17 || id == 18 || id == 19 || id == 22;
        // Snare is two separate instruments. Only suspend the synthetic
        // one if neither output can hear it, even with modulation.
        if (id == 22)
            s.v[snareMuted] = p[4] == 0 && p[5] == 0;
        if (native)
            renderNative();
        else
            generate();
        if (s.age < 0x7fffff00u)
            s.age += N;
        // Width opens the mono blend out to independent OUT and AUX.
        int balance = percent(limit(p[4], 0, 100)), width = percent(limit(p[5], 0, 100));
        int l = mix(balance, 0, width), r = mix(balance, 32767, width);
        int level = percent(limit(p[7], 0, 100));
        // Per-model OUT/AUX calibration, Q12. Apply before clipping the mix.
        static const short gains[24][2] = {
            {4460, 4740}, {3140, 3140}, {4540, 4540}, {4540, 4540}, {4540, 4540}, {3130, 3130},
            {3490, 3490}, {4400, 4850}, {3620, 3320}, {3170, 2670}, {2720, 2720}, {3170, 2710},
            {3610, 3610}, {2590, 2590}, {3020, 3150}, {8500, 5100}, {8500, 4096}, {4551, 4551},
            {4780, 4620}, {4750, 4590}, {3340, 3600}, {4350, 4400}, {4551, 4860}, {8500, 8900}};
        const bool openLpg =
            id < 17 && id != 7 && (id < 2 || id > 4) && !(id == 15 && speechWord() >= 0);
        // The crossfade on a model change still needs the stereo path.
        const bool mainOnly = !(l | r) && !change;
        const short *gain = gains[id];
        // The six-operator models produce the same calibrated signal
        // on both outputs. Their DC histories start equal on every hit.
        // Keep the original stereo crossfade when switching models.
        if (id >= 2 && id <= 4 && !change) {
            finishMono(out, gain[0], level);
            dc[1] = dc[0];
            return;
        }
        if (id == 22 && mainOnly) {
            finishMono(out, gain[0], level);
            return;
        }
        if (openLpg) {
            if (mainOnly)
                finish<true, true>(out, gain, l, r, level, change);
            else
                finish<true, false>(out, gain, l, r, level, change);
        } else {
            if (mainOnly)
                finish<false, true>(out, gain, l, r, level, change);
            else
                finish<false, false>(out, gain, l, r, level, change);
        }
    }
    // Snare OUT and the FM banks are already bounded to 16 bits.
    // Apply gain and DC removal directly to the equal stereo channels.
    // The very first interpolated sample still needs both old channels.
    __attribute__((noinline)) void finishMono(int *__restrict out, int gain, int level) {
        int bias = dc[0], prev = left;
#ifdef __bfin__
        // FM and Snare supply signed 16-bit samples. Keep the DC
        // feedback in full precision and carry its shift to the next
        // sample. The fractional multiply gives Q31 after truncation.
        const int *src = a;
        int *dst = out;
        int last = prev * 32768;
        const u32 factors = unsigned(gain) | (unsigned(level) << 16);
        asm volatile("R3 = 32767 (X); R4 = -32767 (X); R1 = %2 >>> 9;\n\t"
                     "LSETUP(1f,2f) LC0 = %5;\n\t"
                     "1: R0 = [%0++]; R0 = R0.L * %4.L (IS); R0 >>>= 12;\n\t"
                     "R0 = min(R0,R3); R0 = max(R0,R4); %2 = %2 - R1; %2 = %2 + R0;\n\t"
                     "R1 = %2 >>> 9; R0 = R0 - R1; R0 = min(R0,R3); R0 = max(R0,R4);\n\t"
                     "R0 = R0.L * %4.H; R0.L = 0; R2 = R0 >>> 1; %3 = %3 + R2;\n\t"
                     "[%1++] = %3; [%1++] = %3; %3 = R0 >>> 1 || [%1++] = R0;\n\t"
                     "2: [%1++] = R0;"
                     : "+&a"(src), "+&a"(dst), "+&d"(bias), "+&d"(last)
                     : "d"(factors), "a"(N)
                     : "R0", "R1", "R2", "R3", "R4", "LC0", "LT0", "LB0", "ASTAT", "memory");
        prev = last >> 15;
#else
        for (int i = 0; i < N; ++i) {
            const int x = clip((a[i] * gain) >> 12);
            bias += x - (bias >> 9);
            const int u = mul(clip(x - (bias >> 9)), level);
            out[4 * i] = out[4 * i + 1] = (prev + u) * 32768;
            out[4 * i + 2] = out[4 * i + 3] = u * 65536;
            prev = u;
        }
#endif
        // Only the first half-step can differ after a stereo block.
        out[1] = (right + (out[2] >> 16)) * 32768;
        dc[0] = bias;
        dc[1] = 0;
        left = right = prev;
    }
    // Keep one filter history in registers at a time. Even an inaudible
    // AUX needs continuous filter state if Width changes next block.
    template <bool openLpg, bool audible = true>
    static __attribute__((noinline)) void condition(int *__restrict dst, int gain, int *__restrict d,
                                                    int &dcState) {
        int bias = dcState;
        for (int i = 0; i < N; i++) {
            int x = clip((limit(dst[i], -196608, 196608) * gain) >> 12);
            if (openLpg)
                x = colour(x, d);
            bias += x - (bias >> 9);
            // A muted AUX still needs its filter and DC history when
            // Width or AUX rises again. Its output buffer is unused.
            if (audible)
                dst[i] = clip(x - (bias >> 9));
        }
        dcState = bias;
    }
#ifdef __bfin__
    // The resampler has already limited both inputs to signed 16 bits.
    // Pair the two calibrated gains and keep DC states in full precision.
    __attribute__((noinline)) void nativeCondition(const short *gain) {
        int *x = a, *y = b;
        int l = dc[0], r = dc[1];
        u32 gains = u32(gain[0]) | (u32(gain[1]) << 16);
        asm volatile("R3 = 32767 (X); R4 = -32767 (X);\n\t"
                     "LSETUP(1f,2f) LC0 = %5;\n\t"
                     "1: R6 = [%0]; R7 = [%1];\n\t"
                     "R5 = PACK(R7.L,R6.L);\n\t"
                     "R7 = R5.H * %4.H, R6 = R5.L * %4.L (IS);\n\t"
                     "R6 >>>= 12; R7 >>>= 12;\n\t"
                     "R6 = min(R6,R3); R6 = max(R6,R4); R7 = min(R7,R3); R7 = max(R7,R4);\n\t"
                     "R5 = %2 >>> 9; %2 = %2 + R6; %2 = %2 - R5; R5 = %2 >>> 9; R6 = R6 - R5;\n\t"
                     "R5 = %3 >>> 9; %3 = %3 + R7; %3 = %3 - R5; R5 = %3 >>> 9; R7 = R7 - R5;\n\t"
                     "R6 = min(R6,R3); R6 = max(R6,R4); R7 = min(R7,R3);\n\t"
                     "R7 = max(R7,R4) || [%0++] = R6; 2: [%1++] = R7;"
                     : "+&a"(x), "+&a"(y), "+&d"(l), "+&d"(r)
                     : "d"(gains), "a"(N)
                     : "R3", "R4", "R5", "R6", "R7", "LC0", "LT0", "LB0", "ASTAT", "memory");
        dc[0] = l;
        dc[1] = r;
    }
#endif
    template <bool openLpg, bool mainOnly>
    void finish(int *__restrict out, const short *gain, int l, int r, int level, bool change) {
#ifdef __bfin__
        if (!openLpg && (id == 17 || id == 18 || id == 19 || id == 22))
            nativeCondition(gain);
        else
#endif
        {
            condition<openLpg>(a, gain[0], lpg[0], dc[0]);
            if (!openLpg && id == 20 && s.v[49] == 2) {
                // Modal AUX is now zero. Its DC blocker must keep
                // decaying even if Width is raised halfway through a note.
                int bias = dc[1];
                if (bias >> 9) {
                    for (int i = 0; i < N; ++i) {
                        bias -= bias >> 9;
                        if (!mainOnly)
                            b[i] = clip(-(bias >> 9));
                    }
                    dc[1] = bias;
                }
            } else {
                condition<openLpg, !mainOnly>(b, gain[1], lpg[1], dc[1]);
            }
        }
        // Fade from the current main sound to the requested mix over
        // 128 samples at 44.1 kHz. Do this after the converter and DC
        // filter so their startup transients cannot step into the mix.
        if (!openLpg && id == 22 && !s.v[snareMuted] && s.v[snareFade]) {
            int k = 128 - s.v[snareFade];
            for (int i = 0; i < N; ++i)
                b[i] = mix(a[i], b[i], (k + i) << 8);
            s.v[snareFade] -= N;
        }
        if (change)
            stereo<false, true>(out, l, r, level);
        else
            stereo<mainOnly, false>(out, l, r, level);
    }
    template <bool mainOnly, bool change>
    __attribute__((noinline)) void stereo(int *__restrict out, int l, int r, int level) {
#ifdef __bfin__
        if (!mainOnly && !change) {
            // y*f - x*(f-32768) is the same Q15 interpolation, even at
            // f=0. Truncate once here and again after the level multiply.
            const u32 pan = u32(l) | (u32(r) << 16);
            const u32 neg = pan ^ 0x80008000u;
            const int *x = a, *y = b;
            int u = left * 32768, v = right * 32768;
            asm volatile("LSETUP(1f,2f) LC0 = %8;\n\t"
                         "1: R0 = [%4++]; R1 = [%3++];\n\t"
                         "A1 = R0.L * %5.H, A0 = R0.L * %5.L;\n\t"
                         "R2.H = (A1 -= R1.L * %6.H), R2.L = (A0 -= R1.L * %6.L) (T);\n\t"
                         "R1 = R2.H * %7.L, R0 = R2.L * %7.L;\n\t"
                         "R0.L = 0; R1.L = 0;\n\t"
                         "R2 = R0 >>> 1; %0 = %0 + R2;\n\t"
                         "R2 = R1 >>> 1 || [%2++] = %0; %1 = %1 + R2;\n\t"
                         "%0 = R0 >>> 1 || [%2++] = %1; %1 = R1 >>> 1 || [%2++] = R0;\n\t"
                         "2: [%2++] = R1;"
                         : "+&d"(u), "+&d"(v), "+&a"(out), "+&a"(x), "+&a"(y)
                         : "d"(pan), "d"(neg), "d"(level), "a"(N)
                         : "R0", "R1", "R2", "A0", "A1", "LC0", "LB0", "LT0", "ASTAT", "memory");
            left = u >> 15;
            right = v >> 15;
            return;
        }
#endif
        // With Width and AUX down both channels are identical after the
        // first interpolated sample. Preserve the previous stereo pair for
        // that one sample, even when the controls just went back to mono.
        if (mainOnly) {
            int prev = mul(a[0], level);
            out[0] = (left + prev) * 32768;
            out[1] = (right + prev) * 32768;
            out[2] = out[3] = prev * 65536;
#ifdef __bfin__
            // The fractional multiply doubles the product. Clearing the
            // low half truncates at the same bit as mul(), then leaves
            // the result in the high half for both full-rate samples.
            int last = prev * 32768;
            const int *src = a + 1;
            int *dst = out + 4;
            asm volatile("LSETUP(1f,2f) LC0 = %4;\n\t"
                         "1: R0 = [%1++]; R1 = R0.L * %3.L;\n\t"
                         "R1.L = 0; R2 = R1 >>> 1; %0 = %0 + R2;\n\t"
                         "[%2++] = %0; [%2++] = %0;\n\t"
                         "%0 = R1 >>> 1 || [%2++] = R1;\n\t"
                         "2: [%2++] = R1;"
                         : "+&d"(last), "+&a"(src), "+&a"(dst)
                         : "d"(level), "a"(N - 1)
                         : "R0", "R1", "R2", "LC0", "LB0", "LT0", "ASTAT", "memory");
            prev = last >> 15;
#else
            for (int i = 1; i < N; ++i) {
                int u = mul(a[i], level);
                out[4 * i] = out[4 * i + 1] = (prev + u) * 32768;
                out[4 * i + 2] = out[4 * i + 3] = u * 65536;
                prev = u;
            }
#endif
            left = right = prev;
            return;
        }
        const int l0 = left, r0 = right;
        int prevL = left, prevR = right;
        for (int i = 0; i < N; i++) {
            int x = a[i], y = b[i];
            int u = mul(mix(x, y, l), level);
            int v = mul(mix(x, y, r), level);
            if (change && i < 32) {
                u = mix(l0, u, i * 1024);
                v = mix(r0, v, i * 1024);
            }
            out[4 * i] = (prevL + u) * 32768;
            out[4 * i + 1] = (prevR + v) * 32768;
            out[4 * i + 2] = u * 65536;
            out[4 * i + 3] = v * 65536;
            prevL = u;
            prevR = v;
        }
        left = prevL;
        right = prevR;
    }
};
} // namespace twine24
