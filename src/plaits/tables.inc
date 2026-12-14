static int surface(const short *data, int x, int y) {
    const short *base = data + 65 * (y >> 10) + (x >> 10);
    int fx = (x & 1023) * 32, fy = (y & 1023) * 32;
    return mix(interp(base, 0, fx), interp(base, 65, fx), fy);
}
__attribute__((noinline)) void terrain() {
    int z = limit(mul(H, 30106), 0, 28672);
    int ix = limit(z >> 12, 0, 6);
    int radius = 3277 + mul(mul(T, 29490), 32767 - sq(limit(int(f >> 14), 0, 32767))),
        offset = mul(M, 62259) - 32767;
    const short *base = terrains + 4225 * ix;
    for (int i = 0; i < N; i++) {
        u32 p = s.ph[0] += f;
        int x = clip(offset + mul(mul(sinp(p + 0x40000000u), radius), 32767 - mag(offset)));
        int y = mul(sinp(p), radius);
        int u = surface(base, x + 32768, y + 32768), v = surface(base + 4225, x + 32768, y + 32768);
        int height = mix(u, v, limit((z - ix * 4096) * 8, 0, 32767));
        a[i] = height;
        b[i] = sinp(u32(y + height) * 65536u);
    }
}
static int waveId(int x, int y, int bank) {
    int w = x + y * 8 + (bank >= 4 ? 7 - bank : bank) * 64;
    // (192 + n) * 101 modulo 192, for the fourth bank.
    if (w >= 192) {
        w = (w - 192) * 101;
        // The fourth bank has 64 entries, so w is at most 6363.
        w -= 192 * ((w * 10923) >> 21);
    }
    return w;
}
static int quantize(int coord, int amount) {
    int a = coord & 32767;
    return mix(a, limit((a - 16384) * 16 + 16384, 0, 32767), amount);
}
__attribute__((noinline)) void wavetable() {
    // Match the pre-filter on the scan axes, with the longer bank slew.
    s.v[0] += mul(T - s.v[0], 23809);
    s.v[1] += mul(M - s.v[1], 23809);
    s.v[2] += mul(H - s.v[2], 8440);
    int x = s.v[0] * 7, y = s.v[1] * 7, z = s.v[2] * 7;
    int amount = limit(z - 3 * 32768, 0, 32767);
    int dx = quantize(x, amount), dy = quantize(y, amount), dz = quantize(z, amount);
    clear();
    // Eight corners of the wave cube, one oscillator pass per active corner.
    for (int j = 0; j < 8; j++) {
        int gain =
            mul(mul(j & 1 ? dx : 32767 - dx, j & 2 ? dy : 32767 - dy), j & 4 ? dz : 32767 - dz);
        if (gain < 8)
            continue;
        int w = waveId((x >> 15) + (j & 1), (y >> 15) + (j >> 1 & 1), (z >> 15) + (j >> 2));
        u32 p = s.ph[0];
        for (int i = 0; i < N; i++)
            a[i] += mul(wave(w, p += f), gain);
    }
    s.ph[0] += N * f;
    int lp = limit(int(f >> 10), 256, 32767);
    for (int i = 0; i < N; i++) {
        s.v[3] += mul(clip(a[i]) - s.v[3], lp);
        a[i] = s.v[3];
        b[i] = (a[i] + (a[i] < 0 ? 1023 : 0)) & ~1023;
    }
}
// The string machine has fixed quarter-level registration and no
// root doubling. Its two tables are adjacent and always advance together.
static __attribute__((noinline)) u32 rankWave(int *__restrict out, const short *x, u32 p, u32 inc,
                                              int blend, int amp) {
#ifdef __bfin__
    // Two independent interpolations in the fractional MACs. A weight
    // of 32768-frac is represented by subtracting its signed negative.
    u32 cross = u32(blend) | ((u32(blend) ^ 32768u) << 16);
    asm volatile("LSETUP(1f,2f) LC0 = %7;\n\t"
                 "1: %0 = %0 + %3; R0 = %0 >> 25; P1 = R0; P1 = %2 + (P1 << 1); P2 = %6 + P1;\n\t"
                 "R0 = %0 << 7; R0 >>= 17;\n\t"
                 "R2 = W [P1++] (X); R3 = W [P2++] (X); R2 = PACK(R3.L,R2.L); R3 = W [P1] (X); R1 = "
                 "W [P2] (X); R3 = PACK(R1.L,R3.L); R1 = R0; BITSET(R1,15);\n\t"
                 "A1 = R3.H * R0.L, A0 = R3.L * R0.L;\n\t"
                 "R0.H = (A1 -= R2.H * R1.L), R0.L = (A0 -= R2.L * R1.L) (T);\n\t"
                 "A0 = R0.H * %4.L || R2 = [%1]; R1.L = (A0 -= R0.L * %4.H) (T);\n\t"
                 "R1 = R1.L * %5.L (IS); R1 >>>= 17; R2 = R2 + R1; 2: [%1++] = R2;"
                 : "+&d"(p), "+&a"(out)
                 : "a"(x), "d"(inc), "d"(cross), "d"(amp), "a"(258), "a"(N)
                 : "P1", "P2", "R0", "R1", "R2", "R3", "A0", "A1", "LC0", "LB0", "LT0", "ASTAT",
                   "memory");
#else
    for (int i = 0; i < N; ++i) {
        p += inc;
        int k = p >> 25, frac = (p >> 10) & 32767;
        int v = mix(interp(x, k, frac), interp(x + 129, k, frac), blend);
        out[i] += mul(amp, v) >> 2;
    }
#endif
    return p;
}
static __attribute__((noinline)) void rankFilter(Svf &__restrict filter, int *__restrict dst) {
    for (int i = 0; i < N; ++i)
        dst[i] = filter.lp(dst[i]);
}
static __attribute__((noinline)) void chorusTap(const short *__restrict line, int *__restrict left,
                                                int *__restrict right, u32 head, u32 slow, u32 quick,
                                                int depth) {
    slow += 73240;
    quick += 642155;
    head += 2;
    for (int offset = 0; offset < N;) {
        int run = limit(sineRun(slow, 73240), 1, N - offset);
        run = limit(sineRun(quick, 642155), 1, run);
        int mod = mul(fast(slow), 18816) + mul(fast(quick), 1882);
        int d = 22579 + mul(depth, mod);
        u32 n = ((d >> 7) + 1) * 2;
        int frac = (d & 127) * 256;
        slow += 73240 * run;
        quick += 642155 * run;
        int end = offset + run;
#ifdef __bfin__
        // Two signed lanes per aligned word. Leave start-up, delay
        // wrap and counter wrap to the scalar boundary path.
        int start = (head - n) & 4095;
        if (head > n && head + 2 * run >= head && start >= 2 && start + 2 * run <= 4096) {
            const short *src = line + start - 2;
            int *l = left + offset, *r = right + offset;
            u32 weights = u32(frac) | (u32(frac - 32768) << 16);
            asm volatile(
                "R0 = [%0++]; LSETUP(1f,2f) LC0 = %4;\n\t"
                "1: R1 = [%0++];\n\t"
                "A1 = R0.H * %3.L, A0 = R0.L * %3.L || R2 = [%1];\n\t"
                "R0.H = (A1 -= R1.H * %3.H), R0.L = (A0 -= R1.L * %3.H) (T) || R3 = [%2];\n\t"
                "R4 = R0.L (X); R0 >>>= 16; R2 = R2 + R4; R3 = R3 + R0;\n\t"
                "R0 = R1; [%1++] = R2; 2: [%2++] = R3;"
                : "+&a"(src), "+&a"(l), "+&a"(r)
                : "d"(weights), "a"(run)
                : "R0", "R1", "R2", "R3", "R4", "A0", "A1", "LC0", "LT0", "LB0", "ASTAT", "memory");
            offset = end;
            head += 2 * run;
            continue;
        }
#endif
        for (; offset < end; ++offset, head += 2) {
            if (head < n)
                continue;
            int k = (head - n) & 4095, prev = (k - 2) & 4095;
            left[offset] += mix(line[k], head > n ? line[prev] : 0, frac);
            right[offset] += mix(line[k + 1], head > n ? line[prev + 1] : 0, frac);
        }
    }
}
// Plaits HysteresisQuantizer2, asymmetric with a 0.075 step dead band.
// Position in ten-thousandths. 6711 / 2^26 gives the exact integer
// quotient for all positions of the Field chord and pattern controls.
static int selectStep(int pos, int previous, int maximum) {
    int shifted = pos + (pos > 10000 * previous + 5000 ? -750 : 750);
    return limit((shifted * 6711) >> 26, 0, maximum);
}
__attribute__((noinline)) void chord() {
    int index = s.v[49] = selectStep(h * 1122, s.v[49], 10);
    int rotation = id == 6 ? 0 : (T * 20) >> 15;
    // Plaits moves from full divide-down registration to square, then scans
    // the 15 chord waves. Each voice crosses the boundary at a different point.
    int reg = id == 6 ? M * 10 : limit(32767 - mul(M, 70451 >> 1) * 2, 0, 32767) * 7;
    int scan = limit(mul(M - 17531, 35226) * 2, 0, 32767) * 14;
    int w0 = (id == 6 ? 192 : 203) + (reg >> 15), w1 = w0 + 1;
    clear();
    for (int j = 0; j < 5; j++) {
        bool extra = j == 4;
        int note = extra ? rotation & 3 : j;
        int r = chords[4 * index + note], gain = 8192;
        if (id != 6) {
            r = (r << ((3 + rotation - note) >> 2)) >> 2;
            if ((rotation & 3) == note) {
                int frac = T * 20 & 32767;
                gain = (extra ? frac : 32767 - frac) >> 2;
                if (extra)
                    r *= 2;
            }
        } else if (extra)
            break;
        static const int fades[] = {18022, 15401, 16056, 16712, 17367};
        int dest = note - (rotation >> 2) + 5 - int(extra || note < (rotation & 3));
        if (dest >= 5)
            dest -= 5;
        if (dest < 0)
            dest += 5;
        int wt = id == 6 ? 0 : limit(50 * (M - fades[dest]), 0, 32767);
        u32 inc = scale(scale(f, r), 4088 + mul(wt, 17));
        int dry = mul(32767 - wt, limit(131072 - int(inc >> 12), 0, 32767));
        int lo = chord_waves[scan >> 15], hi = chord_waves[1 + (scan >> 15)];
        u32 p = s.ph[j];
        int *destBuffer = id == 6 && (note & 1) ? b : a;
        bool root = id == 14 && !note;
        if (!gain || !(dry | wt)) {
            p += N * inc;
        } else if (id == 6) {
            p = rankWave(destBuffer, waves + 129 * w0, p, inc, reg & 32767, dry);
        } else if (!dry || !wt) {
            // Only one pair is audible outside the short crossfade.
            const short *x = waves + 129 * (dry ? w0 : lo), *y = waves + 129 * (dry ? w1 : hi);
            int blend = (dry ? reg : scan) & 32767, amp = dry + wt;
            for (int i = 0; i < N; ++i) {
                p += inc;
                int k = p >> 25, frac = (p >> 10) & 32767;
                int v = mix(interp(x, k, frac), interp(y, k, frac), blend);
                int val = mul(mul(amp, v), gain);
                destBuffer[i] += val;
                if (root)
                    b[i] += val * 3;
            }
        } else {
            for (int i = 0; i < N; ++i) {
                p += inc;
                int v = mul(dry, mix(wave(w0, p), wave(w1, p), reg & 32767));
                v += mul(wt, mix(wave(lo, p), wave(hi, p), scan & 32767));
                int val = mul(v, gain);
                a[i] += val;
                if (root)
                    b[i] += val * 3;
            }
        }
        s.ph[j] = p;
    }
    if (id == 6) {
        s.sv[0].tune(scale(f, cutoff[t] * 9), 16384);
        s.sv[1].tune(scale(f, cutoff[t] * 13), 16384);
        rankFilter(s.sv[0], a);
        rankFilter(s.sv[1], b);
        int amount = mag(2 * T - 32767), depth = 11469 + mul(T, 21299);
        // Adjacent left/right samples share validity and a read index.
        // Only the last of the three taps exchanges channels.
        const int dry = 32767 - (amount >> 1), wet = mul(amount, 21627);
        // The longest read is under 350 stereo frames, leaving
        // room for all 64 new frames in the 2048-frame delay.
        u32 head = s.head;
        for (int i = 0; i < N; ++i) {
            int l = a[i], r = b[i];
            int k = (head + 2 * i) & 4095;
            history[k] = short(mul(2 * l + r, 10813));
            history[k + 1] = short(mul(2 * r + l, 10813));
            a[i] = b[i] = 0;
        }
        for (int j = 0; j < 3; ++j) {
            u32 phase = 1417339207u * j;
            chorusTap(history, j == 2 ? b : a, j == 2 ? a : b, head, s.ph[6] + phase, s.ph[7] + phase,
                      depth);
        }
        for (int i = 0; i < N; ++i) {
            int k = (head + 2 * i) & 4095;
            a[i] = mul(history[k], dry) + mul(a[i] >> 2, wet) * 2;
            b[i] = mul(history[k + 1], dry) + mul(b[i] >> 2, wet) * 2;
        }
        s.ph[6] += 73240 * N;
        s.ph[7] += 642155 * N;
        s.head = head + 2 * N;
    }
}
// Chiptune advances one step per key trigger, independently per allocated voice.
__attribute__((noinline)) void chip() {
    static const int counts[] = {1, 2, 3, 3, 4, 4, 4, 4, 4, 4, 3};
    if (hit) {
        // Same 0.075-step hysteresis as Plaits. The counter, octave and
        // both selectors persist independently on each allocated voice.
        int key = arp & 3, octave = (arp >> 2) & 3;
        int lastChord = (arp >> 4) & 15, lastPattern = arp >> 8;
        int index = selectStep(h * 1122, lastChord, 10);
        int pattern = selectStep(t * 1200, lastPattern, 11);
        int mode = (pattern * 171) >> 9;
        int n = counts[index], range = 1 << (pattern - mode * 3);
        if (n == 1 && range == 1) {
            key = octave = 0;
        } else if (mode == 3) {
            // Reject immediate repeats, with a hard bound for real time.
            for (int tries = 0; tries < 8; ++tries) {
                noise();
                int raw = int(s.random >> 20);
                int note = n == 3 ? raw - 3 * ((raw * 10923) >> 15) : raw & (n - 1);
                int oct = int(s.random >> 4) & (range - 1);
                if (oct != octave || note != key) {
                    key = note;
                    octave = oct;
                    break;
                }
                if (tries == 7) {
                    key = key + 1 < n ? key + 1 : 0;
                    octave = n == 1 ? (octave + 1) & (range - 1) : oct;
                }
            }
        } else {
            if (mode != 2)
                direction = mode ? -1 : 1;
            key += direction;
            if (key >= n || key < 0) {
                octave += direction;
                key = direction > 0 ? 0 : n - 1;
            }
            if (octave >= range || octave < 0) {
                octave = direction > 0 ? 0 : range - 1;
                if (mode == 2) {
                    direction = -direction;
                    key = n == 1 ? 0 : direction > 0 ? 1 : n - 2;
                    octave = direction > 0 ? 0 : range - 1;
                    if (n == 1)
                        octave += direction;
                }
            }
        }
        arp = key | (octave << 2) | (index << 4) | (pattern << 8);
        s.v[0] = arp_notes[index * 4 + key] << octave;
        s.v[1] = 2048 << octave;
    }
    u32 inc = scale(f, s.v[0]), slave = scale(inc, chip_slave[m]), bass = scale(f, s.v[1]);
    for (int i = 0; i < N; i++) {
        s.ph[0] += inc;
        s.ph[1] = s.ph[0] < inc ? scale(s.ph[0], chip_slave[m]) : s.ph[1] + slave;
        int raw = square(s.ph[1]);
        a[i] = (raw + s.v[2]) >> 2;
        s.v[2] = raw;
        b[i] = tri(s.ph[2] += bass) >> 1 & ~2047;
    }
}
// Align the leading ones and emit only the significant quotient bits.
static int leadingZeros(u32 x) {
#ifdef __bfin__
    int bits;
    u32 positive = x >> 1;
    asm("%0.L = SIGNBITS %1; %0 = %0.L (Z);" : "=d"(bits) : "d"(positive));
    return bits;
#else
    return __builtin_clz(x);
#endif
}
static u32 divide(u32 n, u32 d) {
    if (n < d)
        return 0;
    if (!d)
        return 0xffffffffu;
    int bits = leadingZeros(d) - leadingZeros(n);
    d <<= bits;
    u32 q = 0;
    for (int i = bits; i >= 0; --i) {
        bool take = n >= d;
        n -= take ? d : 0;
        q = q * 2 + take;
        d >>= 1;
    }
    return q;
}
static __attribute__((noinline)) void partial(int *__restrict dest, u32 p, u32 inc, int gain) {
    for (int i = 0; i < N; i++)
        dest[i] += mul(fast(p += inc), gain);
}
__attribute__((noinline)) void additive() {
    static const int organ[] = {1, 2, 3, 4, 6, 8, 10, 12};
    int raw = mul(32767 - mul(19661, H), M);
    int sl = 41 + mul(8151, mul(sq(raw), raw)), bumps = sq(H) * 16;
    int margin = int(divide(1u << 24, sl)) - 4096;

    int adjusted = int(divide(mag(margin) * 256, 256 + (bumps >> 7)));
    if (margin < 0)
        adjusted = -adjusted;
    clear();
    for (int side = 0; side < 2; side++) {
        int count = side ? 8 : 24;
        int center = mul(((count - 1) * 4096 + adjusted) >> 4, T) * 16 - (adjusted >> 1);
        int sum = 0, largest = 0;
        for (int j = 0; j < count; j++) {
            int dist = mag(j * 4096 - center);
            int order = limit(((dist >> 3) * sl) >> 6, 0, 32767);
            int gain = 32767 - order;
            int factor = (32767 + fast(0x40000000u + u32(order) * u32(bumps) * 4u)) >> 1;
            int v = mul(sq(gain), factor);
            s.v[24 + j] = v;
            if (v > largest)
                largest = v;
            s.v[j] = sq(sq(v));
            sum += s.v[j];
        }
        // Near a comb null all fourth powers can round to zero.
        // Scale the whole bank before the power, preserving its ratios.
        if (sum < 128) {
            if (!largest)
                continue;
            int shift = leadingZeros(largest) - 17;
            sum = 0;
            for (int j = 0; j < count; ++j) {
                int v = s.v[24 + j] << shift;
                s.v[j] = sq(sq(v));
                sum += s.v[j];
            }
        }
        int norm = int(divide(1u << 30, sum));
        int *dest = side ? b : a;
        for (int j = 0; j < count; j++) {
            int gain = mul(s.v[j], norm);
            if (gain < 100)
                continue;
            int k = side ? organ[j] : j + 1;
            u32 inc = scale(f, 4096 * k);
            if (inc == top)
                continue;
            // HarmonicOscillator scales each partial by its Nyquist margin.
            gain = mul(gain, 32767 - int(inc >> 16));
            u32 p = s.ph[0] * k;
            partial(dest, p, inc, gain);
        }
    }
    s.ph[0] += N * f;
}
