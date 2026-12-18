// Seven envelopes: six operators plus pitch. Levels in Q10 octaves, phase Q20.
int dxEnvelope(int j, const int *env, int rate, bool reset) {
    int &stage = s.v[j], &pos = s.v[7 + j], &value = s.v[14 + j], &start = s.v[21 + j];
    if (reset) {
        stage = pos = 0;
        value = start = env[7];
    }
    if (!gate && stage != 3) {
        stage = 3;
        pos = 0;
        start = value;
    }
    int speed = stage == 3 ? dx_release[m] : dx_time[m];
    int step = env[stage];
    // Split the products to preserve very slow attacks and avoid wide multiplies.
    int inc = ((step >> 8) * speed) + (((step & 255) * speed) >> 8);
    pos += inc >= 2097152 ? 1048576
                          : limit(((inc >> 8) * rate) + (((inc & 255) * rate) >> 8), 1, 1048576);
    if (pos >= 1048576 && stage < 2) {
        start = env[4 + stage++];
        pos = 0;
    }
    if (pos >= 1048576) {
        value = env[4 + stage];
        pos = 1048576;
        return value;
    }
    int to = env[4 + stage], from = start;
    int x = pos >> 5;
    if (j < 6 && to > from) {
        from = limit(from, 6861, 16384);
        to = limit(to, 6861, 16384);
        x += mul(mul(x, 32767 - x), 21845);
    }
    value = mix(from, to, x);
    return value;
}
// The routing is fixed until the next note. Choose the loop once for
// the whole block. Gain stays in Q6 until the original truncation point.
template <bool modulated, bool add>
static inline __attribute__((always_inline)) void dxSpan(
        int *dest, const int *input, u32 p, u32 step, int start, int delta) {
    int gain = start * 64;
    for (int i = 0; i < N; ++i) {
        const u32 mod = modulated ? u32(input[i]) << 19 : 0;
        p += step;
        int y = mul(fast(p + mod), gain >> 6);
        dest[i] = add ? dest[i] + y : y;
        gain += delta;
    }
}
__attribute__((noinline)) void sixOp() {
    // In the triggered Plaits engine a preset is loaded on a strike.
    // Brightness and envelope speed still follow the live controls.
    if (hit)
        s.v[40] = patch(id, h);
    int index = s.v[40];
    const unsigned char *route = routes + 6 * patches[2 * index];
    int feedback = patches[2 * index + 1];
    bool reset = hit;
    const int *data = dx_data[index];
    if (reset) {
        s.v[41] = s.v[42] = 0;
        s.ph[12] = 0;
    }
    u32 phase = s.ph[12] += data[0];
    int ramp = limit(s.v[41] + data[s.v[41] < 16384 ? 1 : 2], 0, 32767);
    s.v[41] = ramp;
    ramp = limit(2 * ramp - 32767, 0, 32767);
    int wave = phase >> 17;
    switch (data[3]) {
    case 0:
        wave = mag(2 * wave - 32767);
        break;
    case 1:
        wave = 32767 - wave;
        break;
    case 3:
        wave = phase >> 31 ? 32767 : 0;
        break;
    case 4:
        wave = (32767 - sinp(phase)) >> 1;
        break;
    case 5:
        if (phase < u32(data[0]))
            s.v[42] = (noise() + 32768) >> 1;
        wave = s.v[42];
        break;
    }
    int pm = dxEnvelope(6, data + 6, 256, reset) + mul(mul(wave - 16384, ramp), data[4]);
    int am = mul(mul(32767 - wave, ramp), data[5]);
    int octave = limit(pm >> 10, -6, 6);
    u32 base = scale(f, (dx_pitch[pm & 1023] << (6 + octave)) >> 6);
    int note = 0;
    for (int bit = 64; bit; bit >>= 1)
        if (f >= u32(dx_note[note + bit]))
            note += bit;
    for (int j = 0; j < 6; ++j) {
        const int *op = data + 14 + 14 * j;
        s.ph[6 + j] = op[0] < 0 ? u32(-op[0]) : scale(base, op[0]);
        int level = dxEnvelope(j, op + 6, dx_rate_scale[note][op[3]], reset);
        const short *keys = dx_keys[key_index[index * 6 + j]];
        int adjust = interp(keys, note >> 2, (note & 3) * 8192) + dx_velocity[velocity] * op[2];
        if (route[j] & 3)
            // Brightness is +/-16 operator units. Keyboard and velocity use Q4.
            adjust += ((t - 50) * 1311 + 128) >> 8;
        level += limit(adjust, -4096, op[1] * 16) * 8;
        int amp = mul(op[4], am);
        level = mul(clip(level), dx_am[amp >> 7]);
        s.v[34 + j] = dx_gain[limit((level + 8) >> 4, 0, 1024)];
        if (reset)
            s.v[28 + j] = 0;
    }
    int old = reset ? 0 : s.v[43], older = reset ? 0 : s.v[44];
    // Two algorithms feed the output of another operator back to the
    // first. Keep those loops sample-ordered. All other routes can render
    // contiguous spans and resolve the operator routing once per block.
    int *bus[] = {a, b, speechScratch.main};
    int first = 0;
    if (route[0] == 49) {
        // Feedback wraps just the first two or three operators. Each
        // intermediate overwrites bus 1 and the last adds to empty OUT.
        first = route[1] == 28 ? 2 : 3;
        for (int i = 0; i < N; i++) {
            int y = feedback ? ((old + older) * (1 << feedback)) >> 9 : 0;
            for (int j = 0; j < first; ++j) {
                int gain = s.v[28 + j] + (((s.v[34 + j] - s.v[28 + j]) * i) >> 6);
                s.ph[j] += s.ph[6 + j];
                y = mul(fast(s.ph[j] + u32(y) * 524288u), gain);
            }
            older = old;
            a[i] = old = y;
        }
    } else {
        for (int i = 0; i < N; i++)
            a[i] = 0;
    }
    for (int j = first; j < 6; ++j) {
        int code = route[j], src = code >> 4;
        int *dest = bus[code & 3];
        int *input = bus[src == 3 ? 0 : src];
        int start = s.v[28 + j], delta = s.v[34 + j] - start;
        u32 p = s.ph[j], step = s.ph[6 + j];
        if (src == 3) {
            for (int i = 0; i < N; ++i) {
                int mod = feedback ? ((old + older) * (1 << feedback)) >> 9 : 0;
                int y = mul(fast((p += step) + u32(mod) * 524288u), start + ((delta * i) >> 6));
                older = old;
                old = y;
                dest[i] = (code & 4) ? dest[i] + y : y;
            }
        } else if (src) {
            if (code & 4)
                dxSpan<true, true>(dest, input, p, step, start, delta);
            else
                dxSpan<true, false>(dest, input, p, step, start, delta);
        } else if (code & 4) {
            dxSpan<false, true>(dest, nullptr, p, step, start, delta);
        } else {
            dxSpan<false, false>(dest, nullptr, p, step, start, delta);
        }
        s.ph[j] += step * N;
    }
    for (int i = 0; i < N; i++)
        a[i] = b[i] = saturate(a[i]);
    for (int j = 0; j < 6; ++j)
        s.v[28 + j] = s.v[34 + j];
    s.v[43] = old;
    s.v[44] = older;
}
