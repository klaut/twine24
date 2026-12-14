// Independent decays retain fractional error below one Q15 step.
int envelope(int lane, int rate) {
    int &v = s.v[lane];
    if (hit && v == 0)
        v = 32767 * 32768;
    int loss = ((v >> 15) * (rate >> 11)) >> 5;
    v = limit(v - loss, 0, 32767 * 32768);
    return v >> 15;
}
// The analog kick resonator keeps 14 guard bits on the integrator states.
// This preserves the long decay at bass frequencies without 64-bit products.
__attribute__((noinline)) void kick() {
    int attack = limit(4 * H, 0, 32767), feedback = limit(4 * H - 32767, 0, 32767);
    int drive = mul(limit(2 * H - 32767, 0, 32767), limit(32767 - int(f >> 13), 0, 32767));
    int curve = (drive * 100 + 16384) >> 15;
    u32 toneStep = scale(f, kick_tone[t] >> 1);
    int tone = limit(int(toneStep >> 16), 1, 32767);
    int scaleIn = limit(int(divide(34359738, f >> 16)), 1, 65535);
    int loss = kick_loss[m], leak = 655 + mul(T, 2621);
    int rate = body_rate[m * m * 41 >> 12];
    if (hit)
        for (int j = 0; j < 3; j++)
            s.v[j] = 32767 * 32768;
    for (int i = 0; i < N; i++) {
        u32 age = s.age + i;
        int pulseValue = age < 44 ? 20480 : mul(s.v[3], 29053);
        s.v[3] = pulseValue;
        s.v[4] += mul(pulseValue - s.v[4], 7430);
        int edge = pulseValue - s.v[4] + mul(pulseValue, 1442);
        if (edge < 0)
            edge = -mul(1434, swing[limit(-edge >> 2, 0, 1024)]);
        s.v[5] += mul((age < 264 ? 32767 : 0) - s.v[5], 7430);
        if (age == 264)
            s.v[6] = 328 * 65536;
        s.v[6] -= s.v[6] >> 11;
        int excite = clip(((edge + (s.v[6] >> 16)) * scaleIn) >> 10);
        int punch = limit(1434 + 10 * (s.v[7] >> 17) - 2048, 0, 32767);
        int bend = 4096 + mul(6963, mul(s.v[5], attack)) + mul(328, mul(punch, feedback));
        int k = limit(int((f >> 16) * u32(bend) >> 11) * 201 >> 8, 1, 12000);
        int low = s.v[7], band = s.v[8];
        low = limit(low + k * (band >> 14), -536854528, 536854528);
        band = limit(band + k * (excite - (low >> 14)) - ((band >> 16) * loss >> 4), -536854528,
                     536854528);
        s.v[7] = low;
        s.v[8] = band;
        int raw = clip((band >> 14) + mul(edge, leak) * 16);
        s.v[9] += mul(raw - s.v[9], tone);
        int over = saturate(s.v[9] * overdrive[curve * 2] >> 10);
        a[i] = over * overdrive[curve * 2 + 1] >> 12;
        // Synthetic output uses an independent FM envelope and click.
        int env = age < 44 ? 32767 : envelope(0, rate);
        int click = age < 44 ? 32767 : envelope(1, 9739155);
        int fm = age < 57 ? 32767 : envelope(2, sweep_rate[h]);
        s.v[10] += mul(fm - s.v[10], 3277);
        int amt = mul(s.v[10], limit(2 * H, 0, 32767));
        if (age < 57)
            s.ph[0] = 0x40000000u;
        else
            s.ph[0] += f + (f >> 15) * u32((amt * 7) >> 1);
        int wave = mix(-sinp(s.ph[0] + 0x40000000u), tri(s.ph[0]), 13107 - (sq(M) >> 2));
        int z = clip(mul(wave, env) + mul(noise() >> 1, mul(click, T)));
        s.v[11] += mul(z - s.v[11], tone);
        b[i] = s.v[11];
    }
}
// The synthetic snare couples two oscillators. Reflection at reset can
// briefly produce negative phase, so phase is signed Q28.
static int snareOsc(int &phase, int step, int reset, bool coupled) {
    phase += step;
    if (coupled) {
        if (phase >= (1 << 28) + reset)
            phase = (1 << 28) - phase;
    } else if (phase >= 1 << 28)
        phase -= 1 << 28;
    return snare_sine[limit(phase >> 19, 0, 512)];
}
static int pole(int input, int &state, int g) {
    int y = state + mul(g, input - state);
    state = clip(y + y - state);
    return y;
}
static int tilt(int rate, int cents) { return ((rate >> 8) * snare_tilt[cents + 1200]) >> 6; }
// For the high-frequency form the state matrix has opposite
// off-diagonals. Its norm is sqrt((h-g2h)^2 + 4*gh^2) + |1-h-g2h|.
// Test the squared inequality in Q30 without a square root.
static bool boundedHigh(const Svf &v, int variation) {
    if (u32(v.h) > 32768 || u32(v.g2h) > 32767 || u32(v.gh) > 16384 ||
        mag(v.band) + mag(v.low) + variation > 10500)
        return false;
    unsigned a = v.h - v.g2h, b = 2 * v.gh, r = 32896 - mag(32768 - v.h - v.g2h);
    return a * a + b * b <= r * r;
}
#ifdef __bfin__
static inline void shellHigh(Svf &v, int *out, int count, const int *drive) {
    u32 state = (u32(v.low) << 16) | (u32(v.band) & 65535);
    u32 feed = (u32(v.g2h) << 16) | u32(v.gh);
    u32 feedback = (u32(v.gh) << 16) | (u32(-v.h) & 65535);
    asm volatile("LSETUP(1f,2f) LC0 = %6;\n\t"
                 "1: R4 = %0 >>> 16 || R5 = [%2++]; R4 = R5 - R4;\n\t"
                 "A1 = %5; A0 = %5;\n\t"
                 "R5.H = (A1 += R4.L * %3.H), R5.L = (A0 += R4.L * %3.L) (T);\n\t"
                 "A1 = %5; A0 = %5;\n\t"
                 "R6.H = (A1 += %0.L * %4.H), R6.L = (A0 += %0.L * %4.L) (T);\n\t"
                 "R5 = R5 +|- R6; R6 = R5 +|- %0; R4 = R5.L (X);\n\t"
                 "2: %0 = R5 +|+ R6 || [%1++] = R4;"
                 : "+&d"(state), "+&a"(out), "+&a"(drive)
                 : "d"(feed), "d"(feedback), "d"(32768), "a"(count)
                 : "R4", "R5", "R6", "A0", "A1", "LC0", "LT0", "LB0", "ASTAT", "memory");
    v.band = short(state);
    v.low = short(state >> 16);
}
#endif
#ifdef __bfin__
// Tone can mute the upper three shell modes. Advance their integrators
// exactly, including both fractional residues. No output loads or stores
// are needed until Tone brings the mode back into the mix. Use the same
// bounds as freeRing(), and the same drive while a strike is in progress.
// For g + 2*d <= 0.75 in Q15 the existing boundedRing state norm
// bound (<24150) limits the residual to 1.25 * 24150 + 5 < 32768.
// This permits a single signed halfword multiply. The same midpoint
// drives both the low integrator and the audible gain where applicable.
template <bool mix, bool first, bool driven = false, class Sample>
static inline void ringShell(Svf &v, int count, Sample *out, int gain) {
    static_assert(!driven || !mix, "A driven mode only tracks its state");
    int l = v.low * 16384 + v.residueLow, b = v.band * 16384 + v.residueBand;
    u32 coeff = u32(v.g2h) | (u32(~v.h) << 16);
    u32 gains = u32(v.g2h) | (u32(gain) << 16);
    asm volatile("R4 = %1 >>> 14; LSETUP(1f,2f) LC0 = %6;\n\t"
                 "1: R7 = R4.L * %3.H, R6 = R4.L * %3.L (IS);\n\t"
                 "R5 = %0 >>> 14; R7 >>>= 14; R6 >>>= 15; R5 = R5 + R7;\n\t"
                 ".if %9\n\t"
                 "R5 = R5 + R6 (NS) || R7 = [%2++]; R5 = R5 - R7;\n\t"
                 ".else\n\tR5 = R5 + R6;\n\t.endif\n\t"
                 "R5 = R5.L * %4.L (IS); %1 = %1 + R5; R6 = %1 >>> 14; R4 = R4 + R6;\n\t"
                 "R4 >>>= 1;\n\t"
                 ".if %7\n\t"
                 "R7 = %5; R5 = R4.L * R7.H, R4 = R4.L * R7.L (IS); %0 = %0 + R4;\n\t"
                 ".if %8\n\tR5 >>>= 10;\n\t.else\n\t"
                 "R5 = R5 >>> 10 || R7 = [%2]; R5 = R5 + R7;\n\t.endif\n\t"
                 "2: R4 = R6 >>> 0 || [%2++] = R5;\n\t.else\n\t"
                 "R5 = R4.L * %3.L (IS); R4 = R6; 2: %0 = %0 + R5;\n\t.endif"
                 : "+&d"(l), "+&d"(b), "+&a"(out)
                 : "d"(coeff), "d"(-v.gh), "a"(gains), "a"(count),
                   "i"(mix ? 1 : 0), "i"(first ? 1 : 0), "i"(driven ? 1 : 0)
                 : "R4", "R5", "R6", "R7", "LC0", "LT0", "LB0", "ASTAT", "memory");
    v.low = l >> 14;
    v.band = b >> 14;
    v.residueLow = l & 16383;
    v.residueBand = b & 16383;
}
#endif
// During the first two blocks only the overtones have a bounded
// drive. After that all shell inputs are zero.
template <bool first = false>
static __attribute__((noinline)) void
shellMode(Svf &v, int *__restrict out, const int *__restrict input, int count,
          const int *__restrict bleed, int gain, int *__restrict tmp, bool silent) {
#ifdef __bfin__
    if (!first && silent && !(v.low | v.band))
        return;
    if (v.h >= 0 && boundedHigh(v, silent ? 0 : 4260))
        shellHigh(v, tmp, count, input);
    else if (boundedRing(v, count, silent ? 0 : 4260)) {
        const bool narrow = v.g2h + 2 * (~v.h) <= 24576;
        if (!silent && !first && !gain && narrow) {
            // Only the muted modes use the read-only strike as the buffer.
            ringShell<false, false, true>(v, count, input, 0);
        } else if (silent && narrow) {
            if (!first && !gain)
                ringShell<false, false>(v, count, out, gain);
            else
                ringShell<true, first>(v, count, out, gain);
        } else if (silent)
            freeRing<false, true, first>(v, out, count, nullptr, nullptr, gain);
        else
            freeRing<false>(v, out, count, input, bleed, gain);
        return;
    } else
#endif
        filterSpan<Span::Band>(v, tmp, count, input);
    if (!gain)
        return;
    if (silent) {
        for (int i = 0; i < count; ++i)
            out[i] = (first ? 0 : out[i]) + ((tmp[i] * gain) >> 10);
    } else {
        for (int i = 0; i < count; ++i)
            out[i] += ((tmp[i] + bleed[i]) * gain) >> 10;
    }
}
static __attribute__((noinline)) void filterWire(Svf &__restrict v, int *__restrict samples,
                                                 int count) {
    if (v.h == -32769)
        filterSpan<Span::Pluck>(v, samples, count, samples);
    else
        filterSpan<Span::Wire>(v, samples, count, samples);
}
// Snare resets all four lanes together. The largest rate (6391320)
// removes less than 0.003 of the state per frame. Loss rounds down
// to zero at the end, so a positive lane never needs clamping or reset.
static int snareDecay(int &state, int rate) {
    state -= ((state >> 15) * (rate >> 11)) >> 5;
    return state >> 15;
}
// The two oscillators share one reset decision per sample. Keep
// their phases local and specialize the uncoupled part of the range.
template <bool coupled, bool steady = false, bool phaseOnly = false>
static __attribute__((noinline)) void snareBody(int *__restrict phases, int *__restrict steps,
                                                int *__restrict env, int count, int amount,
                                                int cutoff) {
    int p = phases[0], q = phases[1], bodyLp = phases[2];
    int strength = amount * 205;
#ifdef __bfin__
    // Compute both reset comparisons against the old phases. On
    // crossing, a coupled oscillator reflects about the wrap point.
    // After the pitch envelope reaches zero both oscillators have a
    // constant increment for this block. Compute the second one once.
    asm volatile("I0 = %7; I1 = %8;\n\t"
                 ".if %10\n\t"
                 "R5 = [%3]; I2 = R5; R6 = 481 (X); R7 = R5 >>> 10;\n\t"
                 "R7 *= R6; R5 = R5 + R7; I3 = R5;\n\t"
                 ".endif\n\t"
                 "LSETUP(1f,2f) LC0 = %6;\n\t"
                 "1: R3 = 1; R3 <<= 27;\n\t"
                 ".if %9\n\t"
                 "R5 = I0; R6 = -R5; CC = R3 < %0; R4 = R5; IF CC R4 = R6;\n\t"
                 "CC = R3 < %1; IF CC R5 = R6; R4 = R4 + R5;\n\t"
                 ".endif\n\t"
                 ".if %10\n\t"
                 "R3 <<= 1; R5 = I2; R7 = I3; %0 = %0 + R5; %1 = %1 + R7;\n\t"
                 ".else\n\t"
                 "R3 = R3 << 1 || R5 = [%3]; %0 = %0 + R5; R6 = 481 (X); R7 = R5 >>> 10;\n\t"
                 "R7 *= R6; R5 = R5 + R7; %1 = %1 + R5;\n\t.endif\n\t"
                 ".if %9\n\t"
                 "R4 = R4 + R3; CC = %0 < R4; R6 = R3 - %0; IF !CC %0 = R6;\n\t"
                 "CC = %1 < R4; R6 = R3 - %1; IF !CC %1 = R6;\n\t"
                 ".else\n\t"
                 "CC = %0 < R3; R6 = %0 - R3; IF !CC %0 = R6;\n\t"
                 "CC = %1 < R3; R6 = %1 - R3; IF !CC %1 = R6;\n\t"
                 ".endif\n\t"
                 ".if %11\n\t2: %3 += 4;\n\t.else\n\t"
                 "R5 = %0 >>> 19; R6 = %1 >>> 19; R7 = 512 (X); R4 = 0;\n\t"
                 "R5 = min(R5,R7); R6 = min(R6,R7); R5 = max(R5,R4); R6 = max(R6,R4);\n\t"
                 "P1 = R5; P1 = %5 + (P1 << 1); R5 = W [P1] (X);\n\t"
                 "P1 = R6; P1 = %5 + (P1 << 1); R6 = W [P1+1026] (X);\n\t"
                 "R5 = R5 + R6 (NS) || R7 = [%4++]; R3 = 32767 (X); R4 = -R3;\n\t"
                 "R5 = min(R5,R3); R5 = max(R5,R4);\n\t"
                 "R5.L = R5.L * R7.L (T); R5 = R5.L (X); R5 = R5 - %2; R6 = I1; R5 *= R6; R5 >>>= 15;\n\t"
                 "R5 = R5 + %2; R6 = R5 + R5; %2 = R6 - %2; %2 = min(%2,R3);\n\t"
                 "2: %2 = max(%2,R4) || [%3++] = R5;\n\t.endif"
                 : "+&d"(p), "+&d"(q), "+&d"(bodyLp), "+&a"(steps), "+&a"(env)
                 : "a"(snare_mix), "a"(count), "a"(strength), "a"(cutoff), "i"(coupled ? 1 : 0),
                   "i"(steady ? 1 : 0),
                   "i"(phaseOnly ? 1 : 0)
                 : "I2", "I3", "R3", "R4", "R5", "R6", "R7", "I0", "I1", "P1", "LC0", "LB0", "LT0", "CC", "ASTAT",
                   "memory");
#else
    for (int i = 0; i < count; ++i) {
        int inc = steps[i];
        int sign = (p > (1 << 27) ? -1 : 1) + (q > (1 << 27) ? -1 : 1);
        int reset = sign * strength;
        int x = snareOsc(p, inc, reset, coupled);
        int y = snareOsc(q, inc + (inc >> 10) * 481, reset, coupled);
        if (phaseOnly)
            continue;
        int body = clip(mul(x, 19661) * 2 + (y >> 1) - 3277);
        steps[i] = pole(mul(body, env[i]), bodyLp, cutoff);
    }
#endif
    phases[0] = p;
    phases[1] = q;
    phases[2] = bodyLp;
}
static __attribute__((noinline)) void snareMix(int *__restrict samples, const int *__restrict drums,
                                               const int *__restrict amps, int count, int &state,
                                               int cutoff) {
    int wireLp = state;
#ifdef __bfin__
    // Use the same one-pole and two clipping points as pole(). Keep
    // the feedback term, cutoff and limits live across samples.
    // Wire samples are signed Q15. Their envelope can be almost twice
    // unity during the strike, so its halfword is explicitly unsigned.
    asm volatile("R4 = 32767 (X); R5 = -R4; LSETUP(1f,2f) LC0 = %6;\n\t"
                 "1: R0 = [%0]; R3 = [%2++]; R1 = R0 - %3; R1 *= %4;\n\t"
                 "R1 = R1 >>> 15 || R2 = [%1++]; %3 = %3 + R1; R0 = R0 - %3; %3 = %3 + R1;\n\t"
                 "R1 = 3277 (X); R0 = R0 + R1; R0 = min(R0,R4); R0 = max(R0,R5);\n\t"
                 "R3 = R0.L * R3.L (M, IS); %3 = min(%3,R4); %3 = max(%3,R5); R3 >>>= 15; R0 = R3 + R2;\n\t"
                 "R1 = %5; R0 *= R1; R0 >>>= 13; 2: [%0++] = R0;"
                 : "+&a"(samples), "+&a"(drums), "+&a"(amps), "+&d"(wireLp)
                 : "d"(cutoff), "a"(6554), "a"(count)
                 : "R0", "R1", "R2", "R3", "R4", "R5", "LC0", "LT0", "LB0", "ASTAT", "memory");
#else
    for (int i = 0; i < count; ++i) {
        int z = samples[i];
        int wire = clip(z - pole(z, wireLp, cutoff) + 3277);
        samples[i] = ((drums[i] + mul(wire, amps[i])) * 6554) >> 13;
    }
#endif
    state = wireLp;
}
// Exact floor(2^29/d) for d >= 32768. The upper reciprocal seed
// overestimates by at most 1/256 relatively or undershoots by less
// than one after truncation. One Newton step leaves < 0.51 of a
// unit of error before rounding down. Test the next integer once.
static int shellLoss(u32 d) {
    const u32 n = 1u << 29;
    if (d > n)
        return 0;
    int shift = 16 - leadingZeros(d);
    int q = shell_recip[(d >> (shift + 7)) - 256] >> shift;
    int error = int(n) - int(q * d);
    q += ((error >> 6) * q) >> 23;
    return q + ((q + 1) * d <= n);
}
__attribute__((noinline)) void snare() {
    static const int modes[] = {4096, 8192, 13025, 17039, 23020};
    int high = limit(3 * T - 65535, 0, 32767);
    int snap = limit(mul(H, 36045) - 1638, 0, 32767);
    int mixT = limit(T + T / 2, 0, 32767);
    int gains[5] = {6144 + mul(18432, sq(32767 - mixT)) - mul(high, 2048),
                    614 + mul(8192, mixT) - mul(2867, high), high >> 3, sq(high) >> 3,
                    sq(sq(high)) >> 3};
    if (hit || s.ph[0] != f || s.v[12] != m || s.v[13] != h) {
        s.ph[0] = f;
        s.v[12] = m;
        s.v[13] = h;
        for (int j = 0; j < 5; ++j) {
            u32 freq = scale(f, modes[j]);
            u32 q = shell_q[m] >> (j ? 2 : 0);
            int loss = shellLoss(32768u + (freq >> 17) * q);
            tuneNative(s.sv[j], warp(freq, fast_warp), loss);
        }
        u32 cut = f >= 0x08000000u ? 0x7fffffffu : f * 16;
        tuneNative(s.sv[5], warp(cut, fast_warp), shellLoss(32768 + 3 * (cut >> 18)));
        tuneNative(s.sv[6], warp(f >= 61356675u ? 0x7fffffffu : f * 35, fast_warp), snare_lp_q[h]);
    }
    int low = one_pole[f >= 715827882u ? 1024 : (f * 3) >> 21],
        hi = one_pole[f >= 214748364u ? 1024 : (f * 10) >> 21];
    int leak = mul(3277, 32767 - sq(32767 - H));
    int wireRate = wire_decay[((m * (500 + h) + 50) * 5243) >> 19];
    int depth = sq(T);
    int amount = mul(sq(limit(32768 - int(f >> 14), 0, 32767)), depth);
    int bodyRate = tilt(snare_body[m], 7 * h - (((t * t * 12 + 50) * 5243) >> 19));
    int tailRate = tilt(snare_tail[m], -7 * h);
    if (hit) {
        for (int j = 0; j < 4; ++j)
            s.v[j] = 32767 * 32768;
        s.v[4] = 1920 + (((m * 144 + 5) * 3277) >> 15);
        s.v[5] = 0;
    }
    // The snare has no delay line. Reuse its storage for a block of
    // excitation, then run one shell resonance at a time.
    const int index = s.v[5];
    // Native runs have 60 or 72 frames. Both drives vanish at sample 85.
    const bool silent = index >= 85;
    int *tmp = shell.tmp;
    // Read the fixed strike directly. One immutable zero block also
    // supplies the fallback filters after the end of the strike.
    static const int quiet[72] = {};
    const int *overtones = quiet;
    if (silent) {
        // Keep rendering all five modes. The first writes the sum and
        // the others add to it, with no remaining excitation or bleed.
        shellMode<true>(s.sv[0], a, quiet, frames, nullptr, gains[0], tmp, true);
    } else {
        const int *edge = shell_edge + index;
        overtones = shell_overtone + index;
        for (int i = 0; i < frames; ++i)
            shell.amps[i] = mul(overtones[i], leak);
        s.v[5] += frames;
        filterSpan<Span::Band>(s.sv[0], tmp, frames, edge);
        for (int i = 0; i < frames; ++i)
            a[i] = ((tmp[i] + mul(edge[i], leak)) * gains[0]) >> 10;
    }
    for (int j = 1; j < 5; ++j)
        shellMode(s.sv[j], a, overtones, frames, shell.amps, gains[j], tmp, silent);
    // The two noise sources alternate in Plaits' twelve-sample groups.
    // Generate them in that order, then run each filter continuously.
#ifdef __bfin__
    // Order is twelve rectified draws followed by twelve bipolar
    // draws. Keep the full fractional envelope and the LCG in registers.
    // The multiplier is odd. Flipping bit 31 of the LCG state
    // commutes with every step and gives a signed noise sample.
    // wireRate >> 11 stays below 1800. The rectified noise and both
    // rounded envelope terms fit signed halfwords.
    u32 random = s.random ^ 0x80000000u;
    int envWire = s.v[0], *rect = b, *bipolar = tmp;
    asm volatile("LSETUP(1f,4f) LC1 = %8;\n\t"
                 "1: LSETUP(2f,3f) LC0 = %9;\n\t"
                 "2: %0 *= %4; %0 = %0 + %5; R6 = %1 >>> 15; R6 = R6.L * %6.L (IS);\n\t"
                 "R6 >>>= 5; %1 = %1 - R6; R6 = %1 >>> 15; R6 = R6.L * %7.L (IS); R6 >>>= 15;\n\t"
                 "R7 = %0 >>> 16; CC = R7 < 0;\n\t"
                 "R6 = R6.L * R7.L (IS); R7 = 0; IF CC R6 = R7; R6 >>>= 15; 3: [%2++] = R6;\n\t"
                 "LSETUP(5f,6f) LC0 = %9;\n\t"
                 "5: %0 *= %4; %0 = %0 + %5; R7 = %0 >>> 17; 6: [%3++] = R7; 4: NOP;"
                 : "+&d"(random), "+&d"(envWire), "+&a"(rect), "+&a"(bipolar)
                 : "d"(1664525u), "d"(1013904223u), "d"(wireRate >> 11), "d"(snap),
                   "a"(frames == 72 ? 6 : 5), "a"(12)
                 : "R6", "R7", "LC0", "LT0", "LB0", "LC1", "LT1", "LB1", "CC", "ASTAT", "memory");
    s.v[0] = envWire;
    s.random = random ^ 0x80000000u;
#else
    for (int base = 0; base < frames; base += 12) {
        for (int i = base; i < base + 12; ++i) {
            int z = noise();
            b[i] = mul(z > 0 ? z : 0, mul(snareDecay(s.v[0], wireRate), snap));
        }
        for (int i = base; i < base + 12; ++i)
            tmp[i] = noise() >> 1;
    }
#endif
    filterSpan<Span::Band>(s.sv[5], b, frames, b);
    const bool muted = s.v[snareMuted];
    const int *auxSource = muted ? quiet : tmp;
#ifdef __bfin__
    // Linear interpolation needs only the five sub-index bits.
    // Fetch the two adjacent curve entries and keep the sign of
    // the original sum through the final scaling.
    int *shellSum = a, *wire = b;
    asm volatile("LSETUP(1f,2f) LC0 = %7;\n\t"
                 "1: R0 = [%0]; R1 = abs R0 || R2 = [%1]; R1 = min(R1,%4);\n\t"
                 "R3 = R1 >>> 5; P1 = R3; P1 = %3 + (P1 << 1); R3 = 31; R1 = R1 & R3;\n\t"
                 "R3 = W [P1++] (X); R4 = W [P1] (X); R4 = R4 - R3; R4 = R4.L * R1.L (IS);\n\t"
                 "R4 = R4 >>> 5 || R1 = [%2++]; R4 = R4 + R3; CC = R0 < 0;\n\t"
                 "R3 = -R4; IF CC R4 = R3; R4 = R4.L * %5.L (IS) || [%1++] = R1;\n\t"
                 "R4 >>>= 15; R2 <<= 2; R4 = R4 + R2; R4 *= %6; R4 >>>= 13; 2: [%0++] = R4;"
                 : "+&a"(shellSum), "+&a"(wire), "+&a"(auxSource)
                 : "a"(soft_clip), "d"(98303), "d"(32767 - snap), "d"(6554), "a"(frames)
                 : "R0", "R1", "R2", "R3", "R4", "P1", "CC", "ASTAT", "LC0", "LT0", "LB0", "memory");
#else
    for (int i = 0; i < frames; ++i) {
        int dry = mul(saturate(a[i]), 32767 - snap) + 4 * b[i];
        a[i] = (dry * 6554) >> 13;
        b[i] = auxSource[i];
    }
#endif
    if (!muted)
        filterWire(s.sv[6], b, frames);
    const int bodyGain = snappy_gain[100 - h], wireGain = snappy_gain[h];
    // The odd sample of each pair always decays. Quiet even
    // samples hold the previous level. Native runs are multiples of 12.
    int bodyState = s.v[2];
#ifdef __bfin__
    // Even frames can hold at low amplitudes. An odd frame always
    // decays. One loop iteration emits an entire pair.
    int *envDst = tmp;
    asm volatile("R0 = %0 >>> 15; LSETUP(1f,2f) LC0 = %5;\n\t"
                 "1: CC = %0 <= %4; R1 = R0.L * %2.L (IS); R1 >>>= 5; R1 = %0 - R1;\n\t"
                 "IF !CC %0 = R1; R0 = %0 >>> 15; R1 = R0.L * %3.L (IS); R1 >>>= 15;\n\t"
                 "R1 = R0.L * %2.L (IS) || [%1++] = R1; R1 >>>= 5; %0 = %0 - R1;\n\t"
                 "R0 = %0 >>> 15; R1 = R0.L * %3.L (IS); R1 >>>= 15; 2: [%1++] = R1;"
                 : "+&d"(bodyState), "+&a"(envDst)
                 : "d"(bodyRate >> 11), "d"(bodyGain), "d"(983 << 15), "a"(frames / 2)
                 : "R0", "R1", "CC", "ASTAT", "LC0", "LT0", "LB0", "memory");
#else
    for (int i = 0; i < frames; i += 2) {
        int env = bodyState > (983 << 15) ? snareDecay(bodyState, bodyRate) : bodyState >> 15;
        tmp[i] = mul(env, bodyGain);
        tmp[i + 1] = mul(snareDecay(bodyState, bodyRate), bodyGain);
    }
#endif
    s.v[2] = bodyState;
    int fmState = s.v[1], hold = s.v[4], tailState = s.v[3];
    int *steps = shell.low, *amps = shell.amps;
    // Avoid a branch in each frame of the initial held tail. The FM
    // term and f >> 17 fit signed halfwords. The 32767 + FM term needs
    // all sixteen unsigned bits and is multiplied with FU.
    int held = limit(hold, 0, frames);
    hold -= held;
#ifdef __bfin__
    if (held) {
        int *pitch = steps, *level = amps;
        asm volatile(
            "I0 = %8; R0 = %0 >>> 15; LSETUP(1f,2f) LC0 = %7;\n\t"
            "1: R1 = R0.L * %3.L (IS); R1 >>>= 5; %0 = %0 - R1; R0 = %0 >>> 15;\n\t"
            "R1 = R0.L * %4.L (IS); R1 >>>= 15; R2 = %5 >>> 13; R1 = R1.L * R2.L (IS);\n\t"
            "R1 = R1 + %5; R2 = 32767 (X); R2 = R2 + R0; R2 = R2.L * %6.L (FU);\n\t"
            "R0 = I0; R1 = min(R1,R0); R0 = %0 >>> 15; R2 = R2 >>> 15 || [%1++] = R1; 2: [%2++] = R2;"
            : "+&d"(fmState), "+&a"(pitch), "+&a"(level)
            : "d"(6391320 >> 11), "d"(depth), "d"(f >> 4), "d"(wireGain), "a"(held), "a"(1 << 27)
            : "I0", "R0", "R1", "R2", "LC0", "LT0", "LB0", "ASTAT", "memory");
    }
#else
    for (int i = 0; i < held; ++i) {
        int fm = snareDecay(fmState, 6391320);
        int inc = int(f >> 4) + int((f >> 17) * u32(mul(depth, fm)));
        steps[i] = limit(inc, 0, 1 << 27);
        amps[i] = mul(wireGain, 32767 + fm);
    }
#endif
    // Once the high word of the pitch envelope reaches zero it stays
    // there until the next strike. The wire tail must still decay at
    // sample rate, including when the controls change during release.
#ifdef __bfin__
    const bool steady = fmState < (1 << 15) && !held;
#endif
    if (fmState < (1 << 15)) {
        int step = int(f >> 4);
#ifdef __bfin__
        if (held < frames) {
            int *pitch = steps + held, *level = amps + held;
            // One constant pitch, but retain the full per-sample wire decay.
            asm volatile("R0 = %0 >>> 15; LSETUP(1f,2f) LC0 = %6;\n\t"
                         "1: R1 = R0.L * %3.L (IS) || [%1++] = %4; R1 >>>= 5;\n\t"
                         "%0 = %0 - R1; R0 = %0 >>> 15; R1 = R0.L * %5.L (IS);\n\t"
                         "R1 >>>= 15; 2: [%2++] = R1;"
                         : "+&d"(tailState), "+&a"(pitch), "+&a"(level)
                         : "d"(tailRate >> 11), "d"(step), "d"(wireGain), "a"(frames - held)
                         : "R0", "R1", "LC0", "LT0", "LB0", "ASTAT", "memory");
        }
#else
        for (int i = held; i < frames; ++i) {
            steps[i] = step;
            amps[i] = mul(wireGain, snareDecay(tailState, tailRate));
        }
#endif
    } else
        for (int i = held; i < frames; ++i) {
            int fm = snareDecay(fmState, 6391320);
            int inc = int(f >> 4) + int((f >> 17) * u32(mul(depth, fm)));
            steps[i] = limit(inc, 0, 1 << 27);
            amps[i] = mul(wireGain, snareDecay(tailState, tailRate) + fm);
        }
    s.v[1] = fmState;
    s.v[4] = hold;
    s.v[3] = tailState;
    if (muted) {
        // Keep phases, FM, envelopes, and the shared random stream
        // aligned with the hit. The unused filters can rest. Feed
        // zeros into the AUX side of the stereo resampler.
        if (amount > 3277)
            snareBody<true, false, true>(s.v + 8, steps, tmp, frames, amount, low);
        else
            snareBody<false, false, true>(s.v + 8, steps, tmp, frames, amount, low);
        s.v[10] = s.v[11] = 0;
        s.sv[6].band = s.sv[6].low = s.sv[6].residueBand = s.sv[6].residueLow = 0;
        s.v[snareFade] = 128;
        return;
    }
#ifdef __bfin__
    if (steady) {
        if (amount > 3277)
            snareBody<true, true>(s.v + 8, steps, tmp, frames, amount, low);
        else
            snareBody<false, true>(s.v + 8, steps, tmp, frames, amount, low);
    } else
#endif
    if (amount > 3277)
        snareBody<true>(s.v + 8, steps, tmp, frames, amount, low);
    else
        snareBody<false>(s.v + 8, steps, tmp, frames, amount, low);
    snareMix(b, steps, amps, frames, s.v[11], hi);
}
__attribute__((noinline)) void hat() {
    static const int ratios[] = {8192, 10682, 12009, 14639, 15827, 20775};
    static const int hz[] = {200, 7530, 510, 8075, 730, 10500};
    u32 r = divide(f, f / 4096 + 5707);
    for (int j = 0; j < 6; j++) {
        s.ph[12 + j] = scale(f, ratios[j]);
        s.ph[18 + j] = scale(hz[j] * 97392u, r);
    }
    int rate = hat_decay[m];
    u32 clock = scale(f, 131072 - 2 * sq(H));
    int level = 32767 - (M >> 2);
    s.sv[0].tune(hat_cut[t], 5461 - (T >> 4));
    s.sv[1].tune(hat_cut[t], 16384);
    s.sv[2].tune(hat_cut[t], 32768);
    s.sv[3].tune(hat_cut[t], 32768);
    for (int i = 0; i < N; i++) {
        int env = envelope(0, rate), metal = 0, ring = 0;
        int cut = envelope(2, s.v[2] > (32767 << 13) ? rate : cut_rate[m]);
        for (int j = 0; j < 6; j++) {
            metal -= square(s.ph[j] += s.ph[12 + j]) >> 3;
            s.ph[j + 6] += s.ph[18 + j];
            if (j & 1)
                ring += mul(square(s.ph[j + 5]), saw(s.ph[j + 6])) >> 2;
        }
        if ((s.ph[24] += clock) < clock)
            s.v[1] = noise() >> 1;
        int x = mix(clip(s.sv[0].tick(metal)), s.v[1], sq(H));
        int y = mix(clip(s.sv[1].tick(ring) * 3), s.v[1], sq(H));
        int sw = x > 0 ? swing[x >> 5] : x >> 3;
        int l = mul(clip(sw + 3277), mul(env, level)), right = mul(y, mul(level, cut));
        int lo = s.sv[2].low, lo2 = s.sv[3].low;
        int bp = s.sv[2].tick(l), bp2 = s.sv[3].tick(right);
        a[i] = l - ((s.sv[2].low + lo) >> 1) - 2 * bp;
        b[i] = right - ((s.sv[3].low + lo2) >> 1) - 2 * bp2;
    }
}
