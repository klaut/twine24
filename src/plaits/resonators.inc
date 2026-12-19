__attribute__((noinline)) void swarm() {
    clear();
    int spread = mul(sq(H), H);
    int size = swarm_size[m];
    for (int j = 0; j < 8; j++) {
        // Q16 grain phase and Q10 random rate. A strike starts a burst.
        int &clock = s.v[j];
        int &rate = s.v[j + 8];
        if (hit) {
            clock = 32768;
            rate = 16384;
            s.v[j + 24] = 32767;
        } else
            clock += ((grain_rate[t] >> 10) * rate) >> 10;
        if (clock >= 65536 || hit) {
            clock &= 65535;
            s.v[j + 16] = s.v[j + 24];
            s.v[j + 24] = noise();
            rate = mul(rate, 29491 + mul(3276, noise()));
        }
        int expo =
            size < 4096 ? mix(s.v[j + 16], s.v[j + 24], clock >> 1) : (s.v[j + 16] + 32768) >> 1;
        int rank = (j - 3) * 10922;
        int delta = limit(mul(mul(expo, rank), spread) * 48, -48 * 32768, 63 * 32768);
        int semitone = 48 + (delta >> 15);
        int ratio0 = pitch[semitone], ratio1 = pitch[semitone + 1];
        int r = ratio0 + mul(ratio1 - ratio0, delta & 32767);
        u32 inc = scale(scale(f, r), 4096 + (mul(sq(rank), spread) >> 5));
        int distance = limit(((mag(clock - 32768) >> 2) * size) >> 12, 0, 16384);
        int target = size < 4096 ? 4095 : (32767 + fast(0x40000000u + u32(distance) * 131072u)) >> 4;
        int gain = s.v[32 + j];
        s.v[32 + j] = mix(gain, target, 31950);
        size = (size * 993) >> 10;
        u32 p = s.ph[j];
        for (int i = 0; i < N; ++i) {
            p += inc;
            int amp = gain + (((s.v[32 + j] - gain) * i) >> 6);
            a[i] += mul(saw(p), amp);
            b[i] += mul(fast(p), amp);
        }
        s.ph[j] = p;
    }
}
int clocked(int j, u32 rate, u32 inverse, int gain) {
    // Hold each random value until the clock wraps. A two-sample BLEP
    // distributes the edge across the samples surrounding the crossing.
    u32 phase = s.ph[j] += rate;
    int &held = s.v[j], &next = s.v[2 + j];
    int value = next;
    int raw = mul(noise(), gain);
    if (phase < rate || (hit && !s.age && !s.v[6 + j])) {
        int t = int(((phase >> 14) * inverse) >> 15);
        t = limit(t, 0, 32767);
        int delta = raw - held;
        value += mul(delta, sq(t) >> 1);
        next = raw - mul(delta, sq(32767 - t) >> 1);
        held = raw;
        s.v[6 + j] = 1;
    } else
        next = held;
    int amount = limit(int(rate >> 15) - 32768, 0, 32767);
    return mix(clip(value), raw, amount);
}
static int noiseLimit(int x, int &peak) {
    // Plaits peak follower in Q22 with asymmetric attack and release.
    int delta = (mag(x) << 7) - peak;
    peak += delta > 0 ? ((delta >> 8) * 14) : ((delta >> 16) + (delta >> 18));
    int gain = noise_limit[limit(peak >> 16, 64, 2048)];
    return (limit(x, -131071, 131071) * gain) >> 14;
}
__attribute__((noinline)) void filteredNoise() {
    u32 c = clock_rate[t];
    // Multiply by a Q22 pitch ratio in two pieces to retain sub-Hz
    // accuracy at slow clocks. Saturate the faster clock at one draw/sample.
    u32 ratio = clock_ratio[h];
    u32 upper = (c >> 16) * (ratio >> 8);
    u32 lower = (((c & 65535u) * (ratio >> 9)) >> 13) + (((c >> 16) * (ratio & 255)) >> 6);
    u32 c2 = upper > ((0xffffffffu - lower) >> 2) ? 0xffffffffu : (upper << 2) + lower;
    int damp = noise_damp[m];
    tuneNative(s.sv[0], f, damp);
    tuneNative(s.sv[1], scale(f, split[h]), damp);
    u32 originalHz = scale(f, 4458);
    int note = 0;
    for (int bit = 64; bit; bit >>= 1)
        if (originalHz >= u32(dx_note[note + bit]))
            note += bit;
    int gain = noise_amp[m], trim = noise_trim[note];
    u32 inv = divide(1u << 30, c >> 14), inv2 = divide(1u << 30, c2 >> 14);
    if (hit)
        s.v[4] = s.v[5] = 1 << 21;
    for (int start = 0; start < frames; start += 12) {
        for (int i = start; i < start + 12; ++i)
            a[i] = clocked(0, c, inv, gain);
        for (int i = start; i < start + 12; ++i)
            b[i] = clocked(1, c2, inv2, gain);
    }
    filterSpan<Span::Band>(s.sv[1], b, frames, b);
    // Capture the low integrator at each boundary alongside bandpass
    // output. Adjacent states reconstruct the trapezoidal lowpass.
    filterSpan<Span::Noise>(s.sv[0], shell.tmp, frames, a, shell.low);
    for (int i = 0; i < frames; ++i) {
        int x = a[i];
        int bp = shell.tmp[i];
        int low = (shell.low[i] + (i + 1 == frames ? s.sv[0].low : shell.low[i + 1])) >> 1;
        int hp = clip(x - low - ((bp * damp) >> 14));
        int out = h < 50 ? mix(low, bp, H * 2) : mix(bp, -hp, H * 2 - 32766);
        int aux = bp + b[i];
        a[i] = noiseLimit((out * trim) >> 11, s.v[4]);
        b[i] = noiseLimit((aux * trim) >> 11, s.v[5]);
    }
}
// Each of the seven diffuser lines has its own ring and write position.
// Store the decoded value. These masks reproduce the old 12-bit
// quantizer's four step sizes, including truncation towards zero.
// The extra history replaces the unpacking work at every read.
static const int *tapMasks() {
    static const int masks[32] = {-1,  -2,  -2,  -8,  -8,  -8,  -8,  -8,  -8,  -8,  -8,
                                  -32, -32, -32, -32, -32, -32, -32, -32, -32, -32, -32,
                                  -32, -32, -32, -32, -32, -32, -32, -32, -32, -32};
    return masks;
}
static short quantizeTap(int signal) {
    int x = limit(mag(signal), 0, 16383);
    int y = x & tapMasks()[x >> 9];
    return short(signal < 0 ? -y : y);
}
static int movingTap(const short *line, int width, int index, u32 age, int position) {
    int delay = position >> 12;
    if (age < u32(delay))
        return 0;
    int k = index - delay;
    if (k < 0)
        k += width;
    int x = line[k];
    int y = age == u32(delay) ? 0 : line[k ? k - 1 : width - 1];
    return x + (((y - x) * (position & 4095)) >> 12);
}
// A fixed allpass reads and replaces the same sample. Split at
// the wrap so the two inner pointers only need to advance.
template <bool copy = false>
static __attribute__((noinline)) void allpass(short *__restrict line, int length, int &cursor,
                                              u32 age, int *__restrict signal, int frames, int gain,
                                              const int *dry = nullptr) {
    int index = cursor;
    while (frames) {
        int count = limit(length - index, 1, frames);
        short *ptr = line + index;
#ifdef __bfin__
        // Until the first wrap, feedback is exactly zero. Avoid
        // fetching stale delay data and multiplying it by the gain.
        // The central lookup and both large-signal steps are shared.
        int *block = signal;
        const int *in = copy ? dry : signal;
        if (copy)
            dry += count;
        const bool active = age >= u32(length);
        asm volatile(
            "JUMP 5f;\n\t"
            "3: R3 = 16383 (X); R2 = min(R2,R3); R3 = 5632 (X); CC = R2 < R3;\n\t"
            "R3 = -32; IF CC R3 = %7; R2 = R2 & R3;\n\t"
            "CC = R1 < 0; R3 = -R2; IF CC R2 = R3; JUMP 4f;\n\t"
            "5: CC = %8 == 0; IF CC JUMP 6f;\n\t"
            "LSETUP(1f,2f) LC0 = %6;\n\t"
            "1: R0 = W [%0] (X); R1 = [%2++]; R2 = R0.L * %3.L (IS);\n\t"
            "R2 >>>= 3; R1 = R1 + R2;\n\t"
            "R2 = abs R1; CC = %4 < R2; IF CC JUMP 3b;\n\t"
            "P1 = R1; P1 = %5 + (P1 << 1); R2 = W [P1] (X);\n\t"
            "4: R1 *= %3; R1 = R1 >>> 3 || W [%0++] = R2;\n\t"
            "R0 = R0 - R1; 2: [%1++] = R0; JUMP 9f;\n\t"
            "6: LSETUP(7f,8f) LC0 = %6;\n\t"
            "7: R1 = [%2++]; R2 = abs R1; CC = %4 < R2; IF CC JUMP 3f;\n\t"
            "P1 = R1; P1 = %5 + (P1 << 1); R2 = W [P1] (X);\n\t"
            "4: R1 *= %3; R1 = R1 >>> 3 || W [%0++] = R2; R1 = -R1; 8: [%1++] = R1; JUMP 9f;\n\t"
            "3: R3 = 16383 (X); R2 = min(R2,R3); R3 = 5632 (X); CC = R2 < R3;\n\t"
            "R3 = -32; IF CC R3 = %7; R2 = R2 & R3;\n\t"
            "CC = R1 < 0; R3 = -R2; IF CC R2 = R3; JUMP 4b; 9: NOP;"
            : "+&a"(ptr), "+&a"(block), "+&a"(in)
            : "d"(gain), "d"(2047), "a"(short_taps + 2048), "a"(count), "d"(-8), "d"(int(active))
            : "R0", "R1", "R2", "R3", "P1", "CC", "ASTAT", "LC0", "LB0", "LT0", "memory");
#else
        for (int i = 0; i < count; ++i) {
            int y = age < u32(length) ? 0 : ptr[i];
            int v = (copy ? *dry++ : signal[i]) + ((y * gain) >> 3);
            ptr[i] = quantizeTap(v);
            signal[i] = y - ((v * gain) >> 3);
        }
#endif
        age += count;
        index += count;
        if (index == length)
            index = 0;
        signal += count;
        frames -= count;
    }
    cursor = index;
}
// The LFO advances by less than 0.24 sine bins per block. Away
// from the extrema it is monotone. When a run straddles an extremum
// both adjacent table values are within three of the peak, so all
// positions in that run quantize to 0 or all to 4095.
template <bool first>
static __attribute__((noinline)) int modulate(short *__restrict line,
                                              const short *__restrict positions, int *__restrict work,
                                              u32 head, int cursor, int count, int rt, int &state) {
    const int width = first ? 445 : 3422;
    int write = cursor, lp = state;
#ifdef __bfin__
    // Split at integer-delay changes and ring boundaries. Each
    // sub-run reads adjacent pairs with the same integer delay, but
    // still evaluates the exact fractional modulation at every frame.
    constexpr int scale = first ? 43 : 340;
    const int offset = first ? 400 : 3070;
    if (head + count <= u32(offset)) {
        if (first) {
            allpass(line, width, write, head, work, count, 5);
        } else {
            asm volatile("R0 = 65535 (Z); R1 = -R0; LSETUP(1f,2f) LC0 = %2;\n\t"
                         "1: R2 = [%0]; R2 = R2 - %1; R2 = min(R2,R0); R2 = max(R2,R1);\n\t"
                         "R3 = R2 + R2; R2 = R2 + R3; R2 >>>= 2; %1 = %1 + R2; 2: [%0++] = %1;"
                         : "+&a"(work), "+&d"(lp)
                         : "a"(count)
                         : "R0", "R1", "R2", "R3", "LC0", "LT0", "LB0", "ASTAT", "memory");
            state = lp;
        }
        return write;
    }
    while (count) {
        int run = first ? limit(width - write, 1, count) : count;
        int whole = (scale * positions[0]) >> 12;
        if (((scale * positions[run - 1]) >> 12) != whole) {
            int lo = 0;
            while (run - lo > 1) {
                int mid = (run + lo) >> 1;
                if (((scale * positions[mid]) >> 12) == whole)
                    lo = mid;
                else
                    run = mid;
            }
        }
        int delay = offset + whole, read = cursor - delay;
        if (read < 0)
            read += width;
        run = limit(width - read, 1, run);
        // The two neighbors can become valid a frame apart.
        static const short silence[72] = {};
        const short *src = line + read;
        int previous = 0;
        if (head < u32(delay)) {
            run = limit(delay - int(head), 1, run);
            src = silence;
        } else if (head > u32(delay))
            previous = line[read ? read - 1 : width - 1];
        short *dst = line + write;
        asm volatile("LSETUP(1f,2f) LC0 = %9;\n\t"
                     "1: R0 = W [%0++] (Z); R0 = R0.L * %6.L (IS) || R2 = W [%3++] (X);\n\t"
                     "R3 = 4095 (X); R0 = R0 & R3; R1 = %2 - R2; %2 = R2;\n\t"
                     "R1 *= R0; R1 >>>= 12; R2 = R2 + R1;\n\t"
                     ".if %10\n\t"
                     "R0 = R2.L * %7.L (IS) || R1 = [%1]; R0 >>>= 3; R1 = R1 + R0;\n\t"
                     "R0 = abs R1; R3 = 16383 (X); R0 = min(R0,R3); R3 = R0 >>> 9;\n\t"
                     "P1 = R3; P1 = %8 + (P1 << 2); CC = R1 < 0;\n\t"
                     "R3 = [P1]; R1 *= %7; R0 = R0 & R3; R3 = -R0; IF CC R0 = R3;\n\t"
                     "R1 = R1 >>> 3 || W [%4++] = R0; R2 = R2 - R1;\n\t"
                     ".else\n\t"
                     "R2 *= %7; R2 = R2 >>> 15 || R1 = [%1]; R2 = R2 + R1; R2 = R2 - %5;\n\t"
                     "R1 = 65535 (Z); R2 = min(R2,R1); R1 = -R1; R2 = max(R2,R1);\n\t"
                     "R1 = R2 + R2; R2 = R2 + R1; R2 >>>= 2; %5 = %5 + R2; R2 = %5;\n\t"
                     ".endif\n\t"
                     "2: [%1++] = R2;"
                     : "+&a"(positions), "+&a"(work), "+&d"(previous), "+&a"(src), "+&a"(dst),
                       "+&d"(lp)
                     : "d"(scale), "d"(first ? 5 : rt), "a"(tapMasks()), "a"(run), "i"(first ? 1 : 0)
                     : "R0", "R1", "R2", "R3", "P1", "CC", "LC0", "LT0", "LB0", "ASTAT", "memory");
        count -= run;
        head += run;
        cursor += run;
        if (cursor >= width)
            cursor -= width;
        if (first) {
            write += run;
            if (write == width)
                write = 0;
        }
    }
#else
    for (int i = 0; i < count; ++i) {
        int pos = ((first ? 400 : 3070) << 12) + (first ? 43 : 340) * positions[i];
        int y = movingTap(line, width, cursor + i, head + i, pos);
        if (first) {
            int v = work[i] + ((y * 5) >> 3);
            line[write] = quantizeTap(v);
            work[i] = y - ((v * 5) >> 3);
            if (++write == width)
                write = 0;
        } else {
            lp += (3 * limit(work[i] + mul(y, rt) - lp, -65535, 65535)) >> 2;
            work[i] = lp;
        }
    }
#endif
    if (!first)
        state = lp;
    return write;
}
static __attribute__((noinline)) int returnWet(short *__restrict line, int k,
                                               const int *__restrict work, int *__restrict dry,
                                               int count, int amount) {
#ifdef __bfin__
    while (count) {
        int run = limit(3422 - k, 1, count);
        short *output = line + k;
        asm volatile("R5 = 65535 (Z); R6 = -R5; R7 = 16383 (X);\n\t"
                     "LSETUP(1f,2f) LC0 = %5;\n\t"
                     "1: R0 = [%0++]; R1 = abs R0 || R2 = [%1]; R1 = min(R1,R7);\n\t"
                     "R3 = R1 >>> 9; P1 = R3; P1 = %4 + (P1 << 2);\n\t"
                     "R3 = R0 + R0; CC = R0 < 0; R0 = [P1]; R1 = R1 & R0; R0 = -R1;\n\t"
                     "IF CC R1 = R0; R3 = R3 - R2; R3 = min(R3,R5) || W [%2++] = R1;\n\t"
                     "R3 = max(R3,R6); R3 *= %3; R3 >>>= 15; R2 = R2 + R3; 2: [%1++] = R2;"
                     : "+&a"(work), "+&a"(dry), "+&a"(output)
                     : "d"(amount), "a"(tapMasks()), "a"(run)
                     : "R0", "R1", "R2", "R3", "R5", "R6", "R7", "P1", "CC", "LC0", "LT0", "LB0",
                       "ASTAT", "memory");
        count -= run;
        k += run;
        if (k == 3422)
            k = 0;
    }
#else
    for (int i = 0; i < count; ++i) {
        line[k] = quantizeTap(work[i]);
        if (++k == 3422)
            k = 0;
        dry[i] += mul(limit(2 * work[i] - dry[i], -65535, 65535), amount);
    }
#endif
    return k;
}
__attribute__((noinline)) void diffuse(int amount, int rt) {
    int lp = s.v[22];
#ifdef __bfin__
    // At most 16 old samples plus 11 carry frames are live here.
    int *work = reinterpret_cast<int *>(stereoFir + 28);
#else
    int work[72];
#endif
    allpass<true>(history, 125, s.v[24], s.head, work, frames, 5, a);
    allpass(history + 127, 179, s.v[25], s.head, work, frames, 5);
    allpass(history + 308, 268, s.v[26], s.head, work, frames, 5);
    // The final delay reads 3070..3411 samples back, leaving the
    // last 74 words available for a block of 12-bit LFO positions.
    short *positions = history + 8110;
    u32 head = s.head, phase = s.ph[0];
    phase += 0x40000000u;
    const u32 step = 26844u;
#ifdef __bfin__
    // Neither moving line reads history before sample 400. Advance
    // the oscillator exactly, omitting the unused interpolation.
    if (head + frames <= 400)
        phase += step * frames;
    else {
        short *dst = positions;
        int remaining = frames;
        while (remaining) {
            u32 bin = phase >> 23;
            // At most one crossing per block. A rounded-down reciprocal
            // never extends the interpolation beyond the current segment.
            int run = limit(sineRun(phase, step), 1, remaining);
            int base = 32767 + sine[bin], slope = sine[bin + 1] - sine[bin];
            asm volatile("LSETUP(1f,2f) LC0 = %5;\n\t"
                         "1: R0 = %0 << 9; R0 >>= 17; R0 *= %2; R0 >>>= 15;\n\t"
                         "R0 = R0 + %3; R0 >>>= 4; %0 = %0 + %4; 2: W [%1++] = R0;"
                         : "+&d"(phase), "+&a"(dst)
                         : "d"(slope), "d"(base), "d"(step), "a"(run)
                         : "R0", "LC0", "LT0", "LB0", "ASTAT", "memory");
            remaining -= run;
        }
    }
#else
    for (int i = 0; i < frames; ++i) {
        positions[i] = (32767 + sinp(phase)) >> 4;
        phase += step;
    }
#endif
    s.ph[0] = phase - 0x40000000u;
    s.v[29] = modulate<true>(history + 578, positions, work, head, s.v[29], frames, rt, lp);
    modulate<false>(history + 4688, positions, work, head, s.v[30], frames, rt, lp);
    int k = s.v[30];
    allpass(history + 1023, 1652, s.v[27], head, work, frames, -5);
    allpass(history + 2677, 2009, s.v[28], head, work, frames, 5);
    k = returnWet(history + 4688, k, work, a, frames, amount);
    s.head = head < 8192 ? head + frames : 8192;
    s.v[22] = lp;
    s.v[30] = k;
}
// Particle frequencies are capped at 0.25 cycles per sample. After
// the dirty tangent approximation they always use the integrator path.
__attribute__((noinline)) void tuneParticle(int j, int span, int gain) {
    Svf &filter = s.sv[j];
    u32 freq = scale(f, particle_ratio[768 + mul(noise(), span)]);
    if (freq > 0x40000000u)
        freq = 0x40000000u;
    // No high-frequency branch can occur after the particle cap.
    // Only gh from the generic SVF tune is used by this integrator.
    u32 inc = warp(freq, dirty_warp);
    int damp = particle_damp[m];
    int sc = mul(sinp(inc >> 1), sinp((inc >> 1) + 0x40000000u));
    filter.gh = mul(sc, reciprocal[limit((sc * damp + 262144) >> 19, 0, 1024)]);
    filter.g2h = interp(native_tan, inc >> 21, (inc >> 6) & 32767);
    filter.h = -1 - damp;
    int k = limit((freq + (1 << 20)) >> 21, 1, 512);
    int amp = (gain * (dust_freq[k] >> 3)) >> 9;
    s.v[j] = ((amp >> 4) * filter.gh) >> 11;
}
// Between impulses the six filters ring independently. Keep each
// section in registers for the run up to the next excitation.
static void ring(Svf &__restrict v, int *__restrict out, int *end) {
    if (out == end || !(v.band | v.low))
        return;
    filterSpan<Span::Ring>(v, out, end - out, nullptr);
}
// Scan only to the next hit. A hit consumes one extra random draw
// when the interval is tuned. No random word may be skipped.
static inline int firstPulse(u32 &u, u32 threshold) {
    int i = 0;
#ifdef __bfin__
    // Count only when we find a pulse. A quiet window is the
    // common case even at maximum density.
    asm volatile(".irp n,1,2,3,4,5,6,7,8,9,10,11,12\n\t"
                 "%0 *= %2; %0 = %0 + %3; CC = %0 <= %4 (IU); IF CC JUMP .Lp%=_\\n;\n\t.endr\n\t"
                 "%1 = 12; JUMP 1f;\n\t"
                 ".irp n,1,2,3,4,5,6,7,8,9,10,11,12\n\t"
                 ".Lp%=_\\n: %1 = \\n - 1; JUMP 1f;\n\t.endr\n\t"
                 "1: NOP;"
                 : "+&d"(u), "+&d"(i)
                 : "d"(1664525u), "d"(1013904223u), "d"(threshold)
                 : "CC", "ASTAT");
#else
    for (; i < 12; ++i) {
        u = u * 1664525u + 1013904223u;
        if (u <= threshold)
            break;
    }
#endif
    return i;
}
// The final particle filter and string excitation both use damping
// 32768. At low frequencies its loss term is exactly twice the band.
template <bool clamp>
static __attribute__((noinline)) void particleLow(Svf &__restrict v, int *__restrict samples,
                                                  int count) {
    if (v.h < 0)
        filterSpan<clamp ? Span::Particle : Span::Pluck>(v, samples, count, samples);
    else
        for (int i = 0; i < count; ++i)
            samples[i] = lowNative(v, clamp ? clip(samples[i]) : samples[i]);
}
// Six stochastic trains. Retune at most once per 12 samples, without
// changing the random draws or the sample at which a new pitch starts.
__attribute__((noinline)) void particle() {
    int span = mul(sq(H), 768);
    int wet = m < 50 ? sq(2 * M - 32767) : 0;
    int gain = mul(dust_gain[t], dust_q[m]);
    u32 threshold = particles[t];
    int shift = dust_shift[t], inv = dust_inverse[t];
    if (hit)
        s.v[23] = 1 << 21;
    for (int i = 0; i < frames; ++i)
        a[i] = b[i] = 0;
    // Random draws stay in original order. Defer each filter's ringing
    // until its next impulse, including across empty 12-sample intervals.
    int start[6] = {0, 0, 0, 0, 0, 0};
    for (int base = 0; base < frames; base += 12) {
        for (int j = 0; j < 6; ++j) {
            Svf &filter = s.sv[j];
            u32 u = s.random;
            int first = 0;
            if (hit && !base)
                u = u * 1664525u + 1013904223u;
            else
                first = firstPulse(u, threshold);
            if (first < 12) {
                int i = base + first;
                int impulse = (!i && hit) || u == threshold ? 32767 : int(((u >> shift) * inv) >> 15);
                ring(filter, a + start[j], a + i);
                s.random = u;
                tuneParticle(j, span, gain);
                u = s.random;
                while (true) {
                    b[i] += impulse;
                    a[i] += integrate(filter, -filter.low, mul(impulse, s.v[j]));
                    start[j] = ++i;
                    for (; i < base + 12; ++i) {
                        u = u * 1664525u + 1013904223u;
                        if (u <= threshold)
                            break;
                    }
                    if (i == base + 12)
                        break;
                    ring(filter, a + start[j], a + i);
                    impulse = u == threshold ? 32767 : int(((u >> shift) * inv) >> 15);
                }
            }
            s.random = u * 1664525u + 1013904223u;
        }
    }
    for (int j = 0; j < 6; ++j)
        ring(s.sv[j], a + start[j], a + frames);
    // The final lowpass tuning depends only on the current pitch.
    if (hit || s.ph[5] != f) {
        tuneNative(s.sv[6], warp(f, dirty_warp), 32768);
        s.ph[5] = f;
    }
    particleLow<true>(s.sv[6], a, frames);
    if (wet || s.head)
        diffuse(mul(26214, sq(wet)), 8192 + (wet >> 1));
#ifdef __bfin__
    // The input clamp bounds the Q22 follower below bin 2048. The
    // first 65 bins all contain the same gain. Select attack or
    // release without a branch on every zero crossing.
    int *dst = a, peak = s.v[23];
    asm volatile("LSETUP(1f,2f) LC0 = %3;\n\t"
                 "1: R0 = [%0]; R0 = min(R0,%4); R0 = max(R0,%5); R0 <<= 5;\n\t"
                 "R1 = abs R0; R1 <<= 7; R1 = R1 - %1; CC = R1 <= 0;\n\t"
                 "R2 = R1 >>> 16; R3 = R1 >>> 18; R2 = R2 + R3;\n\t"
                 "R1 >>>= 8; R3 = 14; R1 *= R3; IF CC R1 = R2;\n\t"
                 "%1 = %1 + R1; R2 = %1 >>> 16; P1 = R2; P1 = %2 + (P1 << 1);\n\t"
                 "R3 = -%6; R0 = min(R0,%6) || R1 = W [P1] (X);\n\t"
                 "R0 = max(R0,R3); R0 *= R1; R0 >>>= 14; 2: [%0++] = R0;"
                 : "+&a"(dst), "+&d"(peak)
                 : "a"(noise_limit), "a"(frames), "d"(32767), "d"(-32767), "d"(131071)
                 : "R0", "R1", "R2", "R3", "P1", "LC0", "LB0", "LT0", "ASTAT", "CC", "memory");
    s.v[23] = peak;
#else
    for (int i = 0; i < frames; ++i)
        a[i] = noiseLimit(limit(a[i], -32767, 32767) * 32, s.v[23]);
#endif
}
// StringVoice: one period of filtered noise, then a damped feedback loop.
// A short second line implements the dispersive allpass independently.
static int stringPeriod(u32 frequency) {
    if (frequency <= 1050112u)
        return 4090 * 4096;
    if (frequency >= 0x40000000u)
        return 4 * 4096;
    u32 samples = divide(0xffffffffu, frequency);
    u32 rem = 0xffffffffu - samples * frequency + 1;
    for (int i = 0; i < 12; ++i) {
        rem <<= 1;
        samples <<= 1;
        if (rem >= frequency) {
            rem -= frequency;
            ++samples;
        }
    }
    return limit(samples, 16384, 4090 * 4096);
}
// Interpolate the pitch in Q8 semitones, including fractional damping.
static int stringRatio(int pitchQ8) {
    int i = (pitchQ8 >> 8) + 12;
    int r = string_pitch[i];
    return r + (((string_pitch[i + 1] - r) * (pitchQ8 & 255)) >> 8);
}
__attribute__((noinline)) void string() {
    int br = 8192 + mul(sq(T), 24575), damp = 8192 + mul(M, 24575);
    int excite = mul(72 * 256, 32767 - sq(32767 - br)) - 12 * 256;
    int damping = limit(12 * 256 + mul(sq(damp), 60 * 256) + mul(br, 24 * 256), 12 * 256, 84 * 256);
    u32 loop = scale(f, stringRatio(damping));
    if (damp > 31130) {
        int amount = limit((damp - 31130) * 20, 0, 32767);
        loop = u32(mix(int(loop >> 16), 32760, amount)) << 16;
        damping = mix(damping, 32767, amount);
        br = mix(br, 32767, amount);
    }
    if (hit || s.ph[1] != loop) {
        tuneNative(s.sv[1], warp(loop, fast_warp), 32768);
        s.ph[1] = loop;
    }
    if (hit || s.ph[2] != f) {
        s.v[6] = stringPeriod(f);
        s.ph[2] = f;
    }
    int period = s.v[6];
    if (hit) {
        s.v[3] = period >> 12;
        tuneNative(s.sv[0], warp(scale(f, stringRatio(excite)), dirty_warp), 32768);
    }
    int comp = interp(shift, damping >> 8, (damping & 255) << 7);
    int length = period - (((period >> 8) * (32768 - comp)) >> 7);
    int stretch = mul(32767 - sq(32767 - bridge[h]), 7373);
    int correction = limit(((period >> 8) * 109) >> 4, 32768, 68812);
    int shorten = mul(13369 - mul(10093, stretch), correction);
    int bridgeAmount = limit((24 - h) * 1365, 0, 32767);
    int curve = mul(328, sq(bridgeAmount));
    int jitter = mul(sq(limit(4 * bridge[h] - 98301, 0, 32767)), 3277);
    // Glide the fractional read head over one control interval when pitch
    // or damping changes, keeping the pluck length fixed.
    int oldLength = hit ? length : s.v[5];
    int glide = length - oldLength;
    int increment = ((glide >> 8) * 21845) >> 10;
    increment += ((glide & 255) * 341) >> 12;
    s.v[5] = length;
    // Latch the strike cutoff and duration. Dispersion uses a separate noise
    // draw after each block of excitation, as in StringVoice.
    for (int base = 0; base < frames; base += 12) {
        for (int i = base; i < base + 12; ++i) {
            int raw = 0;
            if (s.v[3] > 0) {
                raw = noise();
                --s.v[3];
            }
            b[i] = raw;
        }
        if (h > 26) {
            int rate = 1966 + mul(30800, sq(br));
            for (int i = base; i < base + 12; ++i) {
                s.v[1] += mul((noise() >> 1) - s.v[1], rate);
                a[i] = mul(s.v[1], jitter);
            }
            // Advance the other string's twelve dispersion draws.
            s.random = s.random * 2941245873u + 3167820124u;
        }
    }
    // The pluck filter is independent of the feedback delay. Process
    // the full excitation in one pass, keeping the LCG order above.
    particleLow<false>(s.sv[0], b, frames);
    // This lowpass is an average of two clipped integrator states.
    // |z| <= 32767 means the follower never exceeds bin 64 and all
    // lower bins use exactly the same gain.
    Svf feedback = s.sv[1];
    int bias = s.v[2], bridgeState = s.v[0];
    u32 head = s.head;
    for (int i = 0; i < frames; ++i) {
        auto readDelay = [&](int n) {
            return head < u32(n) ? 0 : int(history[(head - u32(n)) & 4095]);
        };
        int excitation = b[i];
        int delta = h > 26 ? a[i] : h < 24 ? -mul(curve, bridgeState) : 0;
        int nominal = i < 11 ? oldLength + (i + 1) * increment : length;
        int d = limit(nominal + (((nominal >> 8) * delta) >> 7), 16384, 4090 * 4096);
        int apQ6 = mul(d >> 6, stretch);
        int ap = apQ6 >> 6;
        if (ap >= 4)
            d -= (apQ6 * shorten) >> 9;
        int n = d >> 12;
        int x0 = readDelay(n), x1 = readDelay(n + 1), frac = d & 4095;
        int v;
        if (ap >= 4) {
            v = mix(x0, x1, frac * 8);
            int read = head < u32(ap) ? 0 : history[4096 + ((head - ap) & 1023)];
            int w = clip(v + mul(read, ap_gain[h]));
            history[4096 + (head & 1023)] = short(w);
            v = clip(read - mul(w, ap_gain[h]));
        } else {
            // Plaits uses cubic Hermite interpolation in the undispersed loop.
            int c = (x1 - readDelay(n - 1)) >> 1;
            int w = c + x0 - x1;
            int a3 = w + x0 - x1 + ((readDelay(n + 2) - x0) >> 1);
            int r = ((a3 * frac) >> 12) - w - a3;
            v = clip(x0 + (((((r * frac) >> 12) + c) * frac) >> 12));
            history[4096 + (head & 1023)] = 0;
        }
        if (h < 24)
            bridgeState = clip(limit(mag(v) - 819, 0, 32767) * (v > 0 ? 2 : -3));
        int x = clip(v + excitation);
        // Plaits blocks DC before damping with pole 1 - 20 / 48000.
        // Use the previous estimate here. Subtracting the updated one
        // removes some of the note on every trip around the string.
        // bias is Q11. round(2^26 / 2400) = 27962. Even the largest
        // difference of two clipped samples fits the signed product.
        const int ac = x - ((bias + 1024) >> 11);
        bias += (ac * 27962 + 16384) >> 15;
        int z = lowNative(feedback, clip(ac));
        history[head & 4095] = short(z);
        ++head;
        a[i] = mul(z, noise_limit[64] * 2);
        b[i] = mul(excitation, 26214);
    }
    s.sv[1] = feedback;
    s.v[0] = bridgeState;
    s.v[2] = bias;
    s.head = head;
}
// The oscillator state is bounded to +/-30000, so the complex
// multiply fits signed half words and the sums fit signed 32 bits.
// A rotation with gain at most one cannot increase the vector length.
// Each sample adds less than one unit of rounding error and truncating
// the drive adds less than one more. mean bounds the average absolute
// excitation rounded up, so clipping can only matter above this bound.
static inline bool safeRotation(int x, int y, int c, int sn, int drive, int mean) {
    static_assert(N == 64, "Drive bound uses 64 samples at Q15");
    return u32(c * c) + u32(sn * sn) <= (1u << 30) &&
           mag(x) + mag(y) + ((mag(drive) * mean) >> 9) + 2 * N <= 30000;
}
template<bool driven, bool clamp>
static __attribute__((noinline)) void rotate(int &x, int &y, int c, int sn, int drive,
                                             int *__restrict dst, const int *__restrict src) {
    int real = x, imag = y;
#ifdef __bfin__
    u32 pair = (u32(real) & 65535u) | (u32(imag) << 16);
    u32 coeff = (u32(c) & 65535u) | (u32(sn) << 16);
    if (!driven) {
        // After the exciter goes quiet, omit the drive and input read.
        asm volatile("LSETUP(1f,2f) LC0 = %4;\n\t"
                     "1: A0 = %3; A1 = %3;\n\t"
                     "A1 += %0.L * %2.H, A0 += %0.L * %2.L || R3 = [%1];\n\t"
                     "%0.H = (A1 += %0.H * %2.L), %0.L = (A0 -= %0.H * %2.H) (T);\n\t"
                     ".if %7\n\t%0 = min(%0,%5) (V); %0 = max(%0,%6) (V);\n\t.endif\n\t"
                     "R2 = %0.L (X); R3 = R3 + R2; 2: [%1++] = R3;"
                     : "+&d"(pair), "+&a"(dst)
                     : "d"(coeff), "d"(32768), "a"(N), "d"(0x75307530u), "d"(0x8ad08ad0u), "i"(int(clamp))
                     : "R2", "R3", "A0", "A1", "LC0", "LT0", "LB0", "ASTAT", "memory");
    } else {
        // A fractional product's high half is the truncated Q15 drive.
        // Replace its low half with the rounding bias *before* the rotation.
        // The 40-bit accumulators cover the sum, then truncate both lanes.
        // Saturating to signed 16-bit before the tighter +/-30000 clamp
        // does not affect the result.
        asm volatile("LSETUP(1f,2f) LC0 = %6;\n\t"
                     "1: R2 = [%1++]; R2 = R2.L * %4.L || R3 = [%2];\n\t"
                     "R2.L = 32768; A0 = R2; A1 = %5;\n\t"
                     "A1 += %0.L * %3.H, A0 += %0.L * %3.L;\n\t"
                     "%0.H = (A1 += %0.H * %3.L), %0.L = (A0 -= %0.H * %3.H) (T);\n\t"
                     ".if %9\n\t%0 = min(%0,%7) (V); %0 = max(%0,%8) (V);\n\t.endif\n\t"
                     "R2 = %0.L (X); R3 = R3 + R2; 2: [%2++] = R3;"
                     : "+&d"(pair), "+&a"(src), "+&a"(dst)
                     : "d"(coeff), "d"(drive), "d"(32768), "a"(N), "d"(0x75307530u), "d"(0x8ad08ad0u), "i"(int(clamp))
                     : "R2", "R3", "A0", "A1", "LC0", "LT0", "LB0", "ASTAT", "memory");
    }
    real = short(pair);
    imag = short(pair >> 16);
#else
    for (int i = 0; i < N; ++i) {
        int nx = real * c - imag * sn, ny = imag * c + real * sn;
        real = ((nx + 16384) >> 15) + (driven ? mul(drive, src[i]) : 0);
        imag = (ny + 16384) >> 15;
        if (clamp) {
            real = limit(real, -30000, 30000);
            imag = limit(imag, -30000, 30000);
        }
        dst[i] += real;
    }
#endif
    x = real;
    y = imag;
}
// At high Q, mode decay is approximately exp(-pi / Q). Keeping the decay
// factor over one block gives the high-Q end much finer resolution than
// a 16-bit gain per sample. The ringing state carries 15 fractional bits
// across calls to prevent quiet modes from sticking in rounding cycles.
static int ringStep(int &x, int &y, u32 inc, int q) {
    int span = limit(q, 32, 8388607);
    int octave = 26 - leadingZeros(u32(span));
    int keep = modal_keep[32 * octave + ((span >> octave) & 31)];
    int c = sinp(inc * N + 0x40000000u), sn = sinp(inc * N);
    // Cancel the radius loss of the linearly interpolated sine pair.
    int norm = keep + (((1 << 30) - c * c - sn * sn) >> 16);
    c = (c * norm + 16384) >> 15;
    sn = (sn * norm + 16384) >> 15;
    int a = (x + 16384) >> 15, b = (y + 16384) >> 15;
    int lo = x - a * 32768, hi = y - b * 32768;
    x = limit(a * c - b * sn + ((lo * c - hi * sn + 16384) >> 15), -983040000, 983040000);
    y = limit(a * sn + b * c + ((lo * sn + hi * c + 16384) >> 15), -983040000, 983040000);
    return keep;
}
__attribute__((noinline)) void modal() {
    // Smooth structure over the strike, including Plaits' trigger delay.
    int &structure = s.v[48];
    if (hit)
        structure = mul(H, 2820);
    structure += mul(H - structure, 1857);
    int idx = structure >> 9, frac = (structure & 511) * 64;
    int stiffness = interp(stiff, idx, frac), stretchFactor = 4096;
    int damping = m + (100 - m) / 4;
    int br = T + ((32767 - T) >> 2);
    int bright = mul(mul(br, 32767 - mul(9830, structure)), 32767 - mul(9830, percent(damping)));
    int loss = 4915 + mul(mul(bright, 65535 - bright), 27852);
    int q = modal_quality[damping];
    u32 root = scale(f, interp(modal_root, idx, frac));
    // After the excitation dies, only the resonators are still active.
    // The next hit resets the exciter before it is used again.
    int meanAbs = 0;
    bool driven = s.v[49] == 0;
    if (driven) {
        u32 cf = scale(f, pitch[30 + mul(60, 32767 - sq(32767 - br))]);
        tuneNative(s.sv[0], cf, 10923);
        if (hit) {
            // Transform the potentially large excitation impulse into filter state.
            int strength = 6553 - mul(3277, percent(damping));
            int inv = divide(u32(strength) * 65536u, 1 + (cf >> 16));
            int vx = (inv >> 9) * s.sv[0].gh >> 6;
            int vy = (inv >> 9) * (s.sv[0].h < 0 ? mul(s.sv[0].gh, s.sv[0].g2h) : s.sv[0].g2h) >> 6;
            s.sv[0].band = clip(vx * 2);
            s.sv[0].low = clip(vy * 2);
        }
        int peak = 0;
        for (int i = 0; i < N; i++) {
            a[i] = 0;
            b[i] = !i && hit ? s.sv[0].low >> 1 : lowNative(s.sv[0], 0);
            peak |= mag(b[i]);
            meanAbs += mag(b[i]);
        }
        meanAbs = (meanAbs + N - 1) >> 6;
        if (peak < 8 && mag(s.sv[0].band) < 8)
            s.v[49] = 1;
    } else {
        // Only blocks *after* the last quiet strike are entirely silent
        // on AUX. Preserve its last few samples and its DC history.
        s.v[49] = 2;
        for (int i = 0; i < N; ++i)
            a[i] = b[i] = 0;
    }
    for (int j = 0; j < 24; j++) {
        // Normalize the Q12 partial ratio in one shift. This is scale()
        // with the same saturation and rounding at each power of two.
        u32 ratio = stretchFactor * (j + 1);
        int shift = ratio > 8191 ? 19 - leadingZeros(ratio) : 0;
        u32 inc = shift && root >= (top >> shift) ? top : scale(root << shift, ratio >> shift);
        stretchFactor += stiffness;
        stiffness = mul(stiffness, stiffness < 0 ? 30474 : 32113);
        int span = q;
        int decay = decays[limit(q >> 6, 0, 4095)];
        q = ((q >> 7) * loss) >> 8;
        if (inc >= top)
            continue;
        int &real = s.v[2 * j], &imag = s.v[2 * j + 1];
        if (!driven && ((mag(real) | mag(imag)) < 16384)) {
            real = imag = 0;
            continue;
        }
        int x = (real + 16384) >> 15, y = (imag + 16384) >> 15;
        int c = sinp(inc + 0x40000000u), sn = sinp(inc);
        if (driven) {
            int weight = (32767 + fast(0x40000000u + u32(j) * 64424509u)) >> 1;
            int drive = mul(mul(weight, 32767 - int(inc >> 16)), sn) >> 1;
            c = mul(c, decay);
            sn = mul(sn, decay);
            if (safeRotation(x, y, c, sn, drive, meanAbs))
                rotate<true, false>(x, y, c, sn, drive, a, b);
            else
                rotate<true, true>(x, y, c, sn, drive, a, b);
            real = x * 32768;
            imag = y * 32768;
        } else {
            int keep = ringStep(real, imag, inc, span);
            // For long tails keep the audible rotation close to the
            // precise endpoint, including during a live Damping sweep.
            if (span >= 4096)
                decay = 32768 - ((32768 - keep + 32) >> 6);
            decay += ((1 << 30) - c * c - sn * sn + 32768) >> 16;
            c = clip((c * decay + 16384) >> 15);
            sn = clip((sn * decay + 16384) >> 15);
            if (safeRotation(x, y, c, sn, 0, 0))
                rotate<false, false>(x, y, c, sn, 0, a, nullptr);
            else
                rotate<false, true>(x, y, c, sn, 0, a, nullptr);
        }
    }
    for (int i = 0; i < N; i++)
        a[i] >>= 1;
}
