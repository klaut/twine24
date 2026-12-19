// Interpolate adjacent formant entries before synthesizing the glottal pulse.
static int blendHz(int x, int y, int frac) { return x + (((y - x) >> 15) * frac); }
static __attribute__((noinline)) void vocalBand(Svf &__restrict v, int *__restrict out,
                                                const int *__restrict drive, int gain) {
    for (int i = 0; i < N; ++i)
        out[i] += mul(v.tick(drive[i]), gain);
}
__attribute__((noinline)) void vowels(bool useSam, int *out) {
    if (useSam) {
        int coord = 8 * M;
        if (s.age < 2205)
            coord = (9 + (((M + 3 * int(f >> 17) + 7 * T) >> 12) & 7)) * 32768;
        const int *data = sam + 6 * (coord >> 15);
        int amount = coord & 32767;
        for (int j = 0; j < 3; j++) {
            int rate = blendHz(data[2 * j], data[2 * j + 6], amount);
            s.ph[12 + j] = scale(rate, 4096 + mul(10240, T));
            s.v[20 + j] = mix(data[2 * j + 1], data[2 * j + 7], amount);
        }
        for (int i = 0; i < N; i++) {
            u32 p = s.ph[6] += f;
            int z = 0;
            for (int j = 0; j < 3; j++) {
                u32 &phase = s.ph[7 + j];
                phase = p < f ? 0 : phase + s.ph[12 + j];
                z += mul(fast(phase), s.v[20 + j]);
            }
            out[i] = mul(clip(z), 32767 - int(p >> 17)) >> 1;
            int d = (saw(p) >> 1) - s.v[23];
            s.v[23] += mul(d, limit(int(f >> 13), 0, 32767));
            speechScratch.excite[i] = mul(d, 21400);
        }
        return;
    }
    int x = T * 4, y = M * 4;
    const int *data = naive + 10 * ((y >> 15) * 5 + (x >> 15));
    for (int j = 0; j < 5; j++) {
        int r[2];
        for (int k = 0; k < 2; k++) {
            const int *z = data + k * 50 + j * 2;
            r[k] = blendHz(z[0], z[10], x & 32767);
        }
        int inc = blendHz(r[0], r[1], y & 32767);
        if (!j && s.age < 2205)
            inc >>= 1;
        s.sv[j].tune(inc, 819);
        const int *q = data + j * 2 + 1;
        s.v[15 + j] = mix(mix(q[0], q[10], x & 32767), mix(q[50], q[60], x & 32767), y & 32767);
    }
    s.sv[5].tune(77913239, 32768);
    u32 freq = s.age < 2205 ? f >> 1 : f;
    for (int i = 0; i < N; i++) {
        u32 p = s.ph[0] += freq;
        // Plaits' glottal impulse is a low-passed saw difference.
        int pulse = s.v[14] = ((3 * s.v[14] + 2) >> 2) + (p < freq ? 8192 : 0) - int(freq >> 19);
        int drive = s.sv[5].tick(pulse);
        out[i] = 0;
        b[i] = drive;
    }
    for (int j = 0; j < 5; ++j) {
        Svf &v = s.sv[j];
        int gain = s.v[15 + j];
        vocalBand(v, out, b, gain);
    }
    for (int i = 0; i < N; i++) {
        out[i] = clip(out[i] * 11);
        b[i] = clip(b[i] * 11);
    }
}
// Six quantizer positions span the phoneme set and five factory banks.
static int speechBank(int amount) {
    return limit((((amount * 6 - 65536) * 13517 - 26843546) >> 28) - 1, -1, 4);
}
int speechWord() const {
    int k = speechBank(H);
    if (k < 0)
        return -1;
    return word_banks[k] + mul(M, word_banks[k + 1] - word_banks[k]);
}
__attribute__((noinline)) void lpcVoice() {
    int w = speechWord();
    int first, last;
    if (w < 0) {
        int consonant = (M + 3 * T + 7 * int(f >> 17)) >> 12;
        while (consonant >= 10)
            consonant -= 10;
        first = last = s.ph[20] < 65536 ? 5 + consonant : (M * 4 >> 15);
    } else {
        first = word_offsets[w];
        last = word_offsets[w + 1] - 1;
    }
    int frame = limit(first + int(s.ph[20] >> 16), first, last);
    if (s.ph[20] < (1024u << 16))
        s.ph[20] += word_rate[t];
    const short *coeff = lpc_front + frame * 4;
    int blend = w < 0 && frame < 4 ? (M * 4 & 32767) : 0;
    for (int j = 0; j < 2; ++j)
        s.v[30 + j] = blend ? mix(coeff[j + 2], coeff[j + 6], blend) : coeff[j + 2];
    const signed char *tail = lpc_tail + frame * 8;
    for (int j = 0; j < 8; ++j) {
        int x = tail[j] * 256;
        s.v[32 + j] = blend ? mix(x, tail[j + 8] * 256, blend) : x;
    }
    u32 clock = lpc_rate[t];
    for (int i = 0; i < N; i++) {
        if ((s.ph[18] += f) < f)
            s.v[10] = 0;
        if ((s.ph[19] += clock) < clock) {
            int impulse = s.v[10] < 20 ? pulse[s.v[10]++] : 0;
            int e = (coeff[1] ? impulse : noise() >> 8) * coeff[0] >> 2;
            s.v[11] = e;
            // Ten-stage lattice, states updated from the high end down.
            for (int j = 9; j >= 0; j--) {
                e = clip(e - mul(s.v[30 + j], s.v[j]));
                if (j < 9)
                    s.v[j + 1] = clip(s.v[j] + mul(s.v[30 + j], e));
            }
            s.v[0] = e;
        }
        a[i] = s.v[12] + s.v[0];
        b[i] = (s.v[13] + s.v[11]) * 2;
        s.v[12] = s.v[0];
        s.v[13] = s.v[11];
    }
}
__attribute__((noinline)) void speech() {
    int group = 6 * H;
    if (group <= 32767)
        vowels(false, a);
    else
        lpcVoice();
    if (group < 65536) {
        vowels(true, speechScratch.main);
        int amt = limit(32767 - mag(group - 32767), 0, 32767);
        for (int k = 0; k < 2; k++)
            amt = mul(sq(amt), 32767 - amt) * 2 + sq(amt);
        amt = limit(amt, 0, 32767);
        for (int i = 0; i < N; i++) {
            a[i] = mix(clip(a[i]), speechScratch.main[i], amt);
            b[i] = mix(clip(b[i]), speechScratch.excite[i], amt);
        }
    }
}
