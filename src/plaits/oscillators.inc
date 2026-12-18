// Oscillator models. All phase accumulators wrap in unsigned Q0.32.
// Soft clipping is stmlib's rational saturator, sampled up to 3 full scales.
static int saturate(int x) {
    // Only five bits interpolate between samples. Keep those bits
    // directly instead of expanding to Q15 and shifting them back.
    int u = mag(x);
    if (u > 98303) u = 98303;
    int i = u >> 5;
    int v = soft_clip[i] + (((soft_clip[i + 1] - soft_clip[i]) * (u & 31)) >> 5);
    return x < 0 ? -v : v;
}
__attribute__((noinline)) void filtered() {
    u32 cf = scale(f, cutoff[t]);
    if (cf > 0x40000000u)
        cf = 0x40000000u;
    int stage = limit(85197 - 4 * H, 0, 32767);
    int pw = limit(m > 75 ? 81920 - 2 * M : 2 * M - 16384, 16384, 32113);
    int sub = limit((mag(M - 16384) - 9830) * 5, 0, 32767);
    u32 subInc = scale(f, 2052);
    int res = limit(((mag(H - 16384) - 4096) * 2731) >> 10, 0, 32767);
    int gain = limit(H + 4915, 22938 - mul(sq(res), 9830), 32767);
    const int blend = limit(4 * M - 32768, 0, 32767);
    const int damp = svf_damping[h];
    s.sv[0].tune(cf, damp);
    s.sv[1].tune(cf, svf_second[h]);
    for (int i = 0; i < N; i++) {
        u32 p = s.ph[0] += f;
        int x = saw(p);
        if (blend)
            x = mix(x, int(p >> 17) < pw ? -32767 : 32767, blend);
        x = saturate(mul(x - mul(sub, square(s.ph[1] += subInc)), gain));
        int old = s.sv[0].low;
        int bp = s.sv[0].tick(x);
        int lp = (old + s.sv[0].low) >> 1;
        int hp = x - lp - ((clip(bp) * damp) >> 14);
        a[i] = saturate(mul(lp, gain));
        b[i] = saturate(mul(clip(hp), gain));
    }
    // Run the second stage separately so its state stays in registers.
    // Keep the filter moving even when Harmonics takes it out of the mix.
    if (stage) {
        for (int i = 0; i < N; ++i)
            a[i] = mix(a[i], saturate(s.sv[1].lp(a[i])), stage);
    } else {
        for (int i = 0; i < N; ++i)
            s.sv[1].tick(a[i]);
    }
}
int fmRatio() const { return fm_ratios[h]; }
__attribute__((noinline)) void phaseDistortion() {
    u32 inc = scale(f >> 1, fmRatio());
    int depth = mul(sq(T), 32767 - limit(mul(28599, limit(int(inc >> 14), 0, 40000)), 0, 32767));
    // Keep the sub-sample reset remainder to avoid pitch-dependent sidebands.
    int ratioQ = fmRatio();
    int width = limit(m, 0, limit(102 - (int(inc >> 15) * 205 >> 15), 0, 100));
    for (int i = 0; i < N; i++) {
        int main = 0, aux = 0;
        for (int k = 0; k < 2; k++) {
            u32 p = s.ph[0] += f >> 1;
            s.ph[1] += inc;
            if (p < (f >> 1))
                s.ph[1] = scale(p, ratioQ);
            int x = bend(s.ph[1], width, skew, 16056);
            int y = bend(s.ph[2] += inc, width, skew, 16056);
            // Taper modulation at the sync edge and skew the master phasor.
            int phase = p >> 17;
            int w = limit(mul(phase, 32767 - phase) * 4, 0, 32767);
            int offset = mix(phase, sq(sq(phase)), mul(M, 32113));
            int amount = mul(depth, 32767 - sq(32767 - w));
            main +=
                sinp(u32(offset) * 131072u + 0x40000000u + u32(((x + 32767) >> 1) * amount) * 32u);
            aux += sinp(p + 0x40000000u + u32(((y + 32767) >> 1) * depth) * 32u);
        }
        a[i] = main >> 1;
        b[i] = aux >> 1;
    }
}
__attribute__((noinline)) void analog() {
    u32 second = scale(f, detune[h]);
    u32 i1 = scale(f, sync_ratio[t]), i2 = scale(second, sync_ratio[t]);
    int syncRatio = sync_ratio[limit(2 * t - 100, 0, 100)];
    u32 sqf = scale(f, syncRatio);
    // Respect the two-sample minimum pulse on each synced oscillator.
    int minimum = limit(mul(int(sqf >> 16), 30106), 164, 16384);
    int pw = limit(mul(T, 42598) - 4915, minimum, 16384);
    int g1 = limit(T * 8, 0, 32767), g2 = limit((32767 - M) * 8, 655, 32767);
    int shape = limit(M + M / 2, 0, 32767);
    int syncPw = limit(16384 + mul(M - 21627, 47841), 16384, 32604);
    int widths[] = {limit(syncPw, 16384, limit(32768 - mul(int(i1 >> 16), 30106), 16384, 32604)),
                    limit(syncPw, 16384, limit(32768 - mul(int(i2 >> 16), 30106), 16384, 32604))};
    // The upper half of Morph shares a ramp and a flat notch.
    const short *ramp = m < 48 ? variable_saw + 257 * m : saw_ramp;
    int edge = m < 48 ? 257 : saw_edge[m - 48];
    // Both sync masters advance independently. Keep the running phases
    // local, so the inner loops need no voice-state loads or stores.
    const u32 step = f, ratio = sync_ratio[t];
    const int pulseGain = mul(g1, 9830);
    const int low = mul(-32767, pulseGain), high = mul(32767, pulseGain);
    u32 p = s.ph[0], q = s.ph[1], pulse = s.ph[4];
    for (int i = 0; i < N; ++i) {
        p += step;
        q += second;
        pulse += sqf;
        if (p < step)
            pulse = scale(p, syncRatio);
        const int k = q >> 24, frac = (q >> 9) & 32767;
        // Below 48 the table already includes the wrapped endpoint.
        int v = k + 1 < edge ? interp(ramp, k, frac)
                             : mix(k < edge ? ramp[k] : 19114, k == 255 ? ramp[0] : 19114, frac);
        a[i] = (int(pulse >> 17) < pw ? low : high) + mul(v, g2);
    }
    s.ph[4] = pulse;
    p = s.ph[0];
    // AUX's second sync master is a quarter cycle ahead.
    q = s.ph[1] + 0x40000000u;
    u32 x = s.ph[2], y = s.ph[3];
    const int blend = 2 * shape & 32767;
    const int w0 = widths[0], w1 = widths[1];
    for (int i = 0; i < N; ++i) {
        p += step;
        q += second;
        x += i1;
        y += i2;
        if (p < step)
            x = scale(p, ratio);
        if (q < second)
            y = scale(q, ratio);
        int u, v;
        if (shape < 16384) {
            u = mix(tri(x), saw(x), blend);
            v = mix(tri(y), saw(y), blend);
        } else {
            u = mix(saw(x), int(x >> 17) < w0 ? -32767 : 32767, blend);
            v = mix(saw(y), int(y >> 17) < w1 ? -32767 : 32767, blend);
        }
        b[i] = (v - u) >> 1;
    }
    s.ph[0] = p;
    s.ph[1] = q - 0x40000000u;
    s.ph[2] = x;
    s.ph[3] = y;
}
__attribute__((noinline)) void shaping() {
    int slopeQ = 3072 + ((mag(M - 16384) * 5) >> 5);
    int freq = (int(f >> 16) * slopeQ) >> 16;
    int att = aa_shape[limit(freq, 0, 512)];
    int shape = 16384 + mul(H - 16384, att);
    int fold =
        aa_fold[limit((freq * (3072 + (mul(mag(2 * H - 32767), att) * 5 >> 5))) >> 10, 0, 512)];
    const short *sh = shapes + 257 * (shape >> 13);
    int amount = 983 + mul(15073, mul(T, fold)), blend = 32767 - sq(sq(32767 - T));
    for (int i = 0; i < N; i++) {
        u32 p = s.ph[0] += f;
        int v = 128 * 32768 + bend(p, m, slope, 14746) * 127;
        int u = mix(interp(sh, v >> 15, v & 32767), interp(sh + 257, v >> 15, v & 32767),
                    shape * 4 & 32767);
        int index = 16384 + mul(u, amount);
        a[i] = interp(lut_fold, index >> 6, (index & 63) * 512);
        int z = -interp(lut_fold_2, index >> 6, (index & 63) * 512);
        b[i] = mix(sinp(0x80000000u + u32(tri(p)) * 32768u), z, blend);
    }
}
__attribute__((noinline)) void fm() {
    const u32 inc = scale(f >> 1, fmRatio());
    int depth = mul(sq(T), tame[bin(inc)]);
    int fb = M * 2 - 32767, neg = fb < 0 ? sq(fb) >> 1 : 0, pos = fb > 0 ? sq(fb) >> 2 : 0;
    int previous = s.v[0];
    for (int i = 0; i < N; i++) {
        int main = 0, sub = 0;
        for (int k = 0; k < 2; k++) {
            s.ph[1] += inc + u32(int(inc >> 15) * mul(previous, neg));
            int op = sinp(s.ph[1] + u32(mul(previous, pos)) * 131072u);
            int c = sinp((s.ph[0] += f >> 1) + u32(depth * op) * 8u);
            sub += sinp((s.ph[2] += f >> 2) + u32(depth * c) * 2u);
            main += c;
            previous += mul(c - previous, 3380);
        }
        a[i] = main >> 1;
        b[i] = sub >> 1;
    }
    s.v[0] = previous;
}
__attribute__((noinline)) void grain() {
    u32 f1 = formant[t], f2 = scale(f1, split[h]);
    int bleed = 32767 - bleed_gain[h];
    int index = mix(33, m, limit(32767 - int(f >> 17) * 24, 0, 32767));
    const short *carrier = grain_window + grain_start[index];
    u32 z = scale(f, z_ratio[t]);
    int resetRatio = z_ratio[t];
    if (z > 1168698584u) {
        z = 1168698584u; // Plaits caps the Z oscillator at 12 kHz.
        resetRatio = divide(z, f >> 12);
    }
    u32 shiftPhase = u32(z_phase[h]) << 16;
    int offset = h < 34 ? 32767 : (h < 67 ? -sinp(shiftPhase) : 33);
    int dcRate = limit(int(f >> 16), 1, 24000);
    for (int i = 0; i < N; i++) {
        u32 p = s.ph[0] += f;
        s.ph[1] += f1;
        s.ph[2] += f2;
        s.ph[3] += z;
        if (p < f)
            s.ph[1] = s.ph[2] = 0;
        if ((p & 0x7fffffffu) < f)
            s.ph[3] = scale(p & 0x7fffffffu, resetRatio);
        int env = interp(carrier, limit(p >> 24, 0, grain_end[index]), (p >> 9) & 32767);
        int pair = (sinp(s.ph[1]) + sinp(s.ph[2])) >> 1;
        int x = mul(env, mix(pair, 32767, bleed));
        s.v[0] += mul(x - s.v[0], limit(int(f >> 16), 1, 24000));
        a[i] = x - s.v[0];
        // Z oscillator. Restart at both half-cycles and blend the two contours.
        int ramp = (32767 + sinp((p & 0x7fffffffu) + 0x40000000u)) >> 1;
        if (m < 50 && p >> 31)
            ramp = mul(ramp, M * 2);
        int contour = m < 50 ? mix(32767, sinp(p + 0x40000000u), M * 2) : sinp(p + u32(M) * 65536u);
        int zed = mul(mul(offset + sinp(s.ph[3] + shiftPhase), ramp) - offset, contour);
        s.v[1] += mul(clip(zed) - s.v[1], dcRate);
        b[i] = zed - s.v[1];
    }
}
