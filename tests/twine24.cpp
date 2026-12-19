#include <cassert>
#include <cmath>
#include <cstdio>
#include <algorithm>
#include <set>
#include <cstdint>
#include <cstring>
#include "twine24.h"
using mi::u32;
using twine24::Voice;
u32 step(int note) {
    return u32(std::round(440. * std::exp2((note - 69.) / 12) * 4294967296. / 88200));
}
struct TestVoice {
    Voice v{};
    int out[256], p[8] = {1, 40, 50, 50, 0, 100, 24, 90};
    void play(int n, bool fresh = false, int velocity = 120, bool end = false) {
        v.block(out, step(n), p, fresh, fresh, end, velocity);
    }
    double render(int note, int blocks) {
        double sum = 0;
        for (int i = 0; i < blocks; i++) {
            play(note, i == 0);
            for (int k = 0; k < 256; k += 4)
                sum += std::pow(out[k + 2] / 2147483648., 2);
        }
        return std::sqrt(sum / (blocks * 64));
    }
};
void pitchTest() {
    TestVoice a;
    a.p[0] = 11;
    a.p[2] = 0;
    for (int semitones : {-12, 0, 12}) {
        a.p[6] = 24 + semitones;
        int cycles = 0, sub = 0, prev = 0, prevSub = 0;
        for (int block = 0; block < 690; ++block) {
            a.play(69, !block);
            for (int j = 0; j < 256; j += 4) {
                cycles += prev <= 0 && a.out[j + 2] > 0;
                sub += prevSub <= 0 && a.out[j + 3] > 0;
                prev = a.out[j + 2];
                prevSub = a.out[j + 3];
            }
        }
        double expected = 440. * std::exp2(semitones / 12.) * 690 * 64 / 44100.;
        assert(std::abs(cycles - expected) < 2 && std::abs(sub - expected * .5) < 2);
    }
}
void speechTest() {
    TestVoice a;
    a.p[0] = 16;
    const int h[5] = {47, 57, 67, 77, 90};
    std::set<int> words;
    for (int bank = 0; bank < 5; bank++) {
        a.p[1] = h[bank];
        int first = twine24::word_banks[bank];
        int count = twine24::word_banks[bank + 1] - first;
        for (int m = 0; m <= 100; m++) {
            int word = first + mi::mul(mi::percent(m), count);
            if (!words.insert(word).second)
                continue;
            a.p[3] = m;
            double rms = a.render(48, 690);
            assert(a.v.speechWord() == word);
            if (rms < .0001)
                fprintf(stderr, "Silent word %d\n", word);
            assert(rms > .0001);
        }
    }
    assert(words.size() == 92);
}
void diffuserTest() {
    // Compare to v4's single sliding ring, including tails after a dry
    // interval, stale storage, both native block sizes and multiple wraps.
    using namespace twine24;
    Voice voice{};
    std::memset(voice.history, 0x71, sizeof(voice.history));
    short history[8192] = {};
    for (int x = -65536; x <= 65536; ++x) {
        int v = std::min(std::abs(x), 16383);
        int step = v < 512 ? 1 : v < 1536 ? 2 : v < 5632 ? 8 : 32;
        if (std::abs(x) <= 2047)
            assert(short_taps[2048 + x] == Voice::quantizeTap(x));
        assert(Voice::quantizeTap(x) == (x < 0 ? -1 : 1) * (v / step) * step);
    }
    u32 head = 0, phase = 0;
    int lp = 0;
    for (int block = 0; block < 400; ++block) {
        int amount = block % 17 ? 23572 : 0;
        voice.frames = block % 5 ? 72 : 60;
        int expected[72];
        for (int i = 0; i < voice.frames; i++) {
            int dry = voice.a[i] = voice.noise();
            auto tap = [&](int base, int n) {
                return head < u32(n) ? 0 : int(history[(base + n - head) & 8191]);
            };
            auto moving = [&](int base, int p) {
                return mix(tap(base, p >> 12), tap(base, (p >> 12) + 1), (p & 4095) * 8);
            };
            auto stage = [&](int base, int x, int y, int g) {
                int v = x + mul(y, g);
                history[(base - head) & 8191] = Voice::quantizeTap(v);
                return y - mul(v, g);
            };
            int lfo = (32767 + sinp(0x40000000u + phase)) >> 4;
            phase += 26844;
            int x = stage(0, dry, tap(0, 125), 20480);
            x = stage(127, x, tap(127, 179), 20480);
            x = stage(308, x, tap(308, 268), 20480);
            x = stage(578, x, moving(578, (400 << 12) + 43 * lfo), 20480);
            x += mul(moving(4688, (3070 << 12) + 340 * lfo), 23200);
            lp += mul(limit(x - lp, -65535, 65535), 24576);
            x = stage(1023, lp, tap(1023, 1652), -20480);
            x = stage(2677, x, tap(2677, 2009), 20480);
            history[(4688 - head) & 8191] = Voice::quantizeTap(x);
            ++head;
            expected[i] = dry + mul(limit(2 * x - dry, -65535, 65535), amount);
        }
        voice.diffuse(amount, 23200);
        for (int i = 0; i < voice.frames; ++i)
            assert(voice.a[i] == expected[i]);
    }
}
void fixedPointTest() {
    u32 seed = 0;
    for (int i = 0; i < 200000; ++i) {
        seed = seed * 1664525u + 1013904223u;
        u32 divisor = (i & 1) ? 1u << (i % 32) : (seed >> (i % 32)) | 1u;
        assert(Voice::divide(seed, divisor) == seed / divisor);
        u32 q = seed / 160;
        assert(Voice::nativePitch(seed) == q * 147 + ((seed % 160 * 60211u) >> 16));
    }
    for (int i = 0; i < 64; ++i)
        assert(Voice::waveId(i % 8, i / 8, 3) == (i * 101) % 192);
}
void nativeTest() {
    for (int slot : {18, 19, 20, 23}) {
        TestVoice a;
        a.p[0] = slot;
        a.p[1] = 65;
        a.p[2] = 73;
        a.p[3] = slot == 19 ? 8 : 32;
        int first[256];
        // At 64 samples per call the 147/160 converter returns to phase
        // zero every 147 blocks. Check exact time accounting and long tails.
        int generated = 0;
        double early = 0, late = 0;
        for (int j = 0; j < 2205; ++j) {
            a.play(57, j == 0);
            if (!j)
                std::memcpy(first, a.out, sizeof(first));
            generated += a.v.frames;
            assert(a.v.frames == 60 || a.v.frames == 72);
            assert(a.v.carry >= 0 && a.v.carry < 12);
            assert((generated - a.v.carry) * 147 + a.v.srcPhase == (j + 1) * 64 * 160);
            for (int k = 0; k < 256; ++k) {
                double sample = a.out[k] / 2147483648.;
                if (j < 50)
                    early += sample * sample;
                if (j >= 2155)
                    late += sample * sample;
            }
        }
        assert(a.v.srcPhase == 0 && early > 0);
        if (slot == 20 || slot == 23)
            assert(late < early * .001);
        a.v.block(a.out, step(57), a.p, true, false, false, 120);
        assert(std::memcmp(first, a.out, sizeof(first)) != 0);
        // A fresh voice must never read stale state or delay data.
        std::memset(a.v.history, 0x71, sizeof(a.v.history));
        a.play(57, true);
        assert(std::memcmp(first, a.out, sizeof(first)) == 0);
    }
    fprintf(stderr, "48 kHz rate conversion, tails, retriggers and reset passed\n");
}
// Check the bounds used by the Blackfin fast paths independently of
// whether a typical preset happens to exercise each boundary.
void fastPathTest() {
    using namespace twine24;
    for (u32 rate : {26844u, 73240u, 642155u}) {
        // Run length changes only at a 256-unit boundary. Verify
        // both ends of each interval in the final bin, including wrap.
        for (u32 i = 0; i < 32768; ++i)
            for (u32 edge : {0u, 255u}) {
                u32 phase = 0xff800000u + (i << 8) + edge;
                int run = sineRun(phase, rate);
                int exact = 1 + int((~phase) / rate);
                assert(run > 0 && run <= exact && exact - run <= 1);
            }
    }
    for (int i = 0; i <= 2048; ++i) {
        assert(noise_limit[i] >= 0 && noise_limit[i] <= 13107);
        if (i <= 64)
            assert(noise_limit[i] == noise_limit[64]);
    }
    for (int t = 0; t <= 100; ++t) {
        u32 peak = ((u32(particles[t] - 1) >> dust_shift[t]) * u32(dust_inverse[t])) >> 15;
        assert(peak <= 32768 && (6 * peak >> 3) < 32767);
    }
    // Compare the block chorus against the original sample-at-a-time
    // delay, including startup, address wraps and u32 phase rollover.
    alignas(4) short line[4096];
    u32 seed = 0x1376b76du;
    for (short &v : line) {
        seed = seed * 1664525u + 1013904223u;
        v = short(seed >> 16);
    }
    for (int block = 0; block < 3000; ++block) {
        u32 head = block % 4 == 0 ? 0xffffffc0u : u32(2 * block);
        u32 slow = block * 1417339207u, quick = block * 2654435761u;
        int depth = 11469 + block * 7;
        int left[N] = {}, right[N] = {};
        Voice::chorusTap(line, left, right, head, slow, quick, depth);
        for (int i = 0; i < N; ++i) {
            head += 2;
            slow += 73240;
            quick += 642155;
            int d = 22579 + mul(depth, mul(fast(slow), 18816) + mul(fast(quick), 1882));
            u32 delay = ((d >> 7) + 1) * 2;
            int k = (head - delay) & 4095, prev = (k - 2) & 4095;
            for (int ch = 0; ch < 2; ++ch) {
                int want = head < delay ? 0
                                        : mix(line[k + ch], head > delay ? line[prev + ch] : 0,
                                              (d & 127) * 256);
                assert((ch ? right : left)[i] == want);
            }
        }
    }
    fprintf(stderr, "Chorus delay boundaries, LFO bins and gain ranges passed\n");
}
void resonatorBoundsTest() {
    using namespace twine24;
    // Check each reciprocal interval from both sides, including exact divisors.
    auto checkLoss = [](u32 d) { assert(Voice::shellLoss(d) == int((1u << 29) / d)); };
    for (u32 q = 1; q <= 16384; q++) {
        u32 d = (1u << 29) / q;
        if (d > 32768)
            checkLoss(d - 1);
        checkLoss(d);
        checkLoss(d + 1);
    }
    for (int shift = 0; shift <= 14; ++shift)
        for (u32 i = 256; i < 512; ++i) {
            u32 d = i << (shift + 7);
            checkLoss(d);
            checkLoss(d + 1);
            if (d > 32768)
                checkLoss(d - 1);
        }
    int pulse = 0, edge = 0;
    for (int i = 0; i < 144; ++i) {
        pulse = i < 47 ? 20480 : i == 47 ? 18432 : mi::mul(pulse, 25941);
        edge += mi::mul(pulse - edge, 24576);
        assert(shell_edge[i] == 4 * (pulse - edge) + mi::mul(pulse, 786));
        assert(shell_overtone[i] == mi::mul(pulse, 3408));
    }
    for (int i = 0; i < 513; ++i) {
        assert(snare_mix[i] == mi::mul(snare_sine[i], 19661) * 2 - 3277);
        assert(snare_mix[i + 513] == (snare_sine[i] >> 1));
    }
    // Sweep both coefficient layouts at the state bound. Check every
    // midpoint and every remainder against the clamped scalar update.
    u32 random = 1835;
    auto draw = [&]() {
        random = random * 1664525u + 1013904223u;
        return random >> 1;
    };
    int high = 0, low = 0;
    for (int run = 0; run < 12000; ++run) {
        Svf v{};
        Voice::tuneNative(v, draw(), draw() % 16385);
        bool driven = run % 3 != 0;
        int variation = driven ? 4260 : 0;
        int room = (v.h < 0 ? 11000 : 10500) - variation;
        v.low = int(draw() % (room + 1));
        v.band = room - v.low;
        if (run & 1)
            v.low = -v.low;
        if (run & 2)
            v.band = -v.band;
        v.residueLow = draw() & 16383;
        v.residueBand = draw() & 16383;
        if (v.h < 0) {
            if (!Voice::boundedRing(v, 72, variation))
                continue;
            ++low;
        } else {
            if (!Voice::boundedHigh(v, variation))
                continue;
            ++high;
        }
        Svf ref = v;
        for (int i = 0; i < 72; ++i) {
            int x = driven ? shell_overtone[(run & 4 ? 72 : 0) + i] : 0;
            int diff = x - v.low, bp;
            if (v.h < 0) {
                int r = diff - mi::mul(v.band, v.g2h) - ((v.band * (~v.h)) >> 14);
                assert(mag(r) <= 65535);
                // Snare uses a 16-bit product inside this coefficient bound.
                if (v.g2h + 2 * (~v.h) <= 24576)
                    assert(mag(r) <= 32767);
                int b = v.band * 16384 + v.residueBand + v.gh * r;
                bp = (v.band + (b >> 14)) >> 1;
                int l = v.low * 16384 + v.residueLow + v.g2h * bp;
                v.low = l >> 14;
                v.band = b >> 14;
                v.residueBand = b & 16383;
                v.residueLow = l & 16383;
            } else {
                assert(mag(diff) <= 32767);
                bp = ((diff * v.gh + 16384) >> 15) - ((16384 - v.band * v.h) >> 15);
                int dl = ((diff * v.g2h + 16384) >> 15) + ((v.band * v.gh + 16384) >> 15);
                assert(mag(dl) <= 32767 && mag(v.low + dl) <= 32767 && mag(bp - v.band) <= 32767);
                v.low += 2 * dl;
                v.band = 2 * bp - v.band;
            }
            assert(bp == Voice::bandNative(ref, x));
            assert(ref.low == v.low && ref.band == v.band);
            assert(ref.residueLow == v.residueLow && ref.residueBand == v.residueBand);
        }
    }
    assert(low > 1000 && high > 1000);
    fprintf(stderr, "Resonator bounds, shell drive and reciprocal checks passed\n");
}
// Field level is a post-blend, linear Q15 trim. Check the default against
// the same voice at 75 and full scale, including 6-note sums and both outputs.
void levelTest() {
    const int notes[] = {48, 55, 60, 64, 67, 72};
    double peak = 0, chordPeak = 0;
    for (int id = 1; id <= 24; ++id) {
        double sum[2] = {};
        int mix[160][256] = {};
        for (int note : notes) {
            TestVoice before, after, full;
            for (TestVoice *v : {&before, &after, &full})
                v->p[0] = id;
            before.p[7] = 75;
            after.p[7] = 95;
            full.p[7] = 100;
            for (int i = 0; i < 160; ++i) {
                for (TestVoice *v : {&before, &after, &full})
                    v->play(note, !i, 127);
                for (int k = 0; k < 256; k++) {
                    double x = after.out[k] / 2147483648.;
                    peak = std::max(peak, std::abs(x));
                    mix[i][k] += after.out[k] >> 3;
                    sum[0] += std::pow(before.out[k] / 2147483648., 2);
                    sum[1] += x * x;
                    assert(std::abs(x - full.out[k] / 2147483648. * .95) < .00008);
                }
            }
        }
        for (const auto &frame : mix)
            for (int v : frame)
                chordPeak = std::max(chordPeak, std::abs(v / 2147483648.));
        double db = 10 * std::log10(sum[1] / sum[0]);
        assert(db > 2.04 && db < 2.07);
    }
    assert(peak < .951 && chordPeak < .714);
    fprintf(stderr, "Level 75 to 95 across 24 models, peak %.3f, 6-note /8 test mix %.3f\n",
            peak, chordPeak);
}
// Compare each mix with the two isolated outputs of the same strike. Use
// percentages here so the reference never calls the DSP's fixed-point mixer.
static void stereoOutputTest() {
    for (int model = 1; model <= 24; ++model) {
        long long energy[3] = {};
        for (int pass = 0; pass < 4; ++pass) {
            TestVoice voice[7];
            const int note = 36 + 12 * pass;
            for (auto &v : voice) {
                v.p[0] = model;
                v.p[1] = 50;
                v.p[7] = 95;
            }
            for (int j = 0; j < 208; ++j) {
                const int aux = (17 * j + 11) % 101, width = (29 * j + 19) % 101;
                // Keep the two changing mixes audible from the strike.
                // snareAuxTest separately checks the wake-up fade from mute.
                const int mixes[][2] = {{0, 0}, {100, 0}, {0, 100}, {100, 100},
                                        {50, 0}, {aux, width}, {1 + j % 100, 0}};
                for (int k = 0; k < 7; ++k) {
                    auto &v = voice[k];
                    if (pass) {
                        v.p[1] = pass == 1 ? 0 : pass == 2 ? 100 : j % 101;
                        v.p[2] = (j * 3) % 101;
                        v.p[3] = 100 - (j * 5) % 101;
                    }
                    v.p[4] = mixes[k][0];
                    v.p[5] = mixes[k][1];
                    v.play(note, !j, 112, j == 172);
                }
                for (int i = 0; i < 256; i += 4) {
                    const int a = voice[0].out[i + 2] / 65536;
                    const int b = voice[1].out[i + 2] / 65536;
                    if (!pass) {
                        energy[0] += 1LL * a * a;
                        energy[1] += 1LL * b * b;
                        energy[2] += 1LL * (a - b) * (a - b);
                    }
                    for (int k = 0; k < 7; ++k) {
                        const int *samples = voice[k].out + i;
                        const double w = mixes[k][1] / 100.;
                        const double mono = a + (b - a) * mixes[k][0] / 100.;
                        for (int ch = 0; ch < 2; ++ch) {
                            const double expected = mono * (1 - w) + (ch ? b : a) * w;
                            const int v = samples[2 + ch] / 65536;
                            const int error = int(std::ceil(std::abs(v - expected) - 1.e-8));
                            // Two independently rounded endpoints plus Q15
                            // mix, separation and level rounding.
                            assert(error <= 8);
                        }
                        if (!w || (model >= 3 && model <= 5))
                            assert(samples[2] == samples[3]);
                    }
                }
            }
        }
        // The three six-operator banks intentionally duplicate OUT on AUX.
        // Every other model must have a distinct second output at noon.
        assert(energy[0] && energy[1]);
        assert((energy[2] == 0) == (model >= 3 && model <= 5));
    }
    puts("All 24 models passed isolated OUT, AUX mix and stereo Width checks.");
}
// Trigger a single C4 with both timbre controls at noon. The matching
// Plaits Voice test uses TRIG and LEVEL patched, level=1, no modulation.
// Measure the last 10 ms window within 20 dB of the strongest window.
// The port uses fixed point and has its own resampler, so allow some drift.
static void physicalDecayTest() {
    auto time = [](int model, int initial, int later) {
        TestVoice v;
        v.p[0] = model;
        v.p[1] = 50;
        v.p[5] = 0;
        v.p[7] = 95;
        double bins[1400] = {};
        for (int j = 0; j < 1400 * 441 / 64; ++j) {
            v.p[3] = j * 64 < 8820 ? initial : later;
            v.play(60, !j, 112);
            for (int i = 0; i < 64; ++i) {
                double x = v.out[4 * i + 2] / 2147483648.;
                bins[(j * 64 + i) / 441] += x * x;
            }
        }
        const double threshold = *std::max_element(bins, bins + 1400) * .01;
        assert(threshold > 0);
        int end = 1400;
        while (end && bins[end - 1] < threshold) --end;
        return end * .01;
    };
    for (int model : {20, 21}) {
        const double shortHit = time(model, 0, 0);
        const double middle = time(model, 50, 50);
        const double longHit = time(model, 75, 75);
        if (model == 20) {
            assert(std::abs(shortHit - .19) < .05);
            assert(std::abs(middle - 1.55) < .2);
            assert(std::abs(longHit - 11.85) < 1.25);
        } else {
            assert(std::abs(shortHit - .04) < .025);
            assert(std::abs(middle - .65) < .15);
            assert(std::abs(longHit - 2.74) < .45);
        }
        // A turn after 200 ms changes the current note without retriggering.
        assert(time(model, 100, 0) < .5);
        assert(time(model, 50, 100) > middle * 2);
        printf("Model %d, 20 dB decay at 0, 50, 75: %.2f, %.2f, %.2f s\n",
               model, shortHit, middle, longHit);
    }
}
// Compare a sleeping AUX to the full renderer on the left of hard stereo.
// Width changes only the mix. The phase, pitch and decay clocks must agree.
static void snareAuxTest() {
    for (int control : {4, 5})
        for (int note : {24, 48, 70, 98})
            for (int duration : {1, 11, 76, 236}) {
                TestVoice muted, full;
                muted.p[0] = full.p[0] = 23;
                muted.p[5] = 0;
                for (int k = 0; k < duration; ++k) {
                    for (int j = 1; j <= 3; ++j)
                        muted.p[j] = full.p[j] = (k * (j + 1) + 29 * j) % 101;
                    muted.play(note, k == 0, 112, k == 24);
                    full.play(note, k == 0, 112, k == 24);
                    for (int i = 0; i < 256; i += 2) {
                        assert(muted.out[i] == full.out[i]);
                        assert(muted.out[i] == muted.out[i + 1]);
                    }
                    assert(muted.v.s.random == full.v.s.random);
                    for (int j : {0, 1, 2, 3, 4, 5, 8, 9})
                        assert(muted.v.s.v[j] == full.v.s.v[j]);
                }
                muted.p[control] = 100;
                TestVoice raw = muted;
                raw.v.s.v[Voice::snareFade] = 0;
                for (int block = 0; block < 3; ++block) {
                    muted.play(note);
                    raw.play(note);
                    for (int i = 0; i < 64; ++i) {
                        int expected = block < 2 ? twine24::mix(raw.v.a[i], raw.v.b[i],
                                                               (64 * block + i) << 8)
                                                 : raw.v.b[i];
                        assert(muted.v.a[i] == raw.v.a[i]);
                        assert(muted.v.b[i] == expected);
                    }
                }
                // A strike with audible AUX must never inherit a fade.
                muted.p[control] = 0;
                muted.play(note);
                muted.p[control] = 100;
                muted.v.block(muted.out, step(note), muted.p, true, false, false, 112);
                assert(!muted.v.s.v[Voice::snareFade] && !muted.v.s.v[Voice::snareMuted]);
            }
    puts("Snare main samples, random stream, envelopes, oscillator phases, AUX and Width ramps passed.");
}
void modelResponseTest() {
    // Quantizer thresholds on both sides of every chord/pattern boundary.
    for (int value = 0; value <= 100; ++value)
        for (int i = 0; i < 12; ++i)
            for (int scale : {1122, 1200}) {
                int x = value * scale;
                int max = scale == 1122 ? 10 : 11;
                int want = (x + (x > i * 10000 + 5000 ? -750 : 750)) / 10000;
                assert(Voice::selectStep(x, i, max) == std::min(max, want));
            }
    for (int id : {3, 4, 5}) {
        TestVoice a, b;
        a.p[0] = b.p[0] = id;
        a.play(60, true);
        b.play(60, true);
        a.p[1] = 100;
        for (int k = 0; k < 30; ++k) {
            a.play(60);
            b.play(60);
            assert(!std::memcmp(a.out, b.out, sizeof(a.out)));
        }
        a.v.block(a.out, step(60), a.p, true, false, false, 120);
        assert(a.v.s.v[40] == (id - 2) * 32 - 1);
    }
    TestVoice v;
    v.p[0] = 9;
    v.p[1] = 50;
    double aux = 0;
    for (int block = 0; block < 160; ++block) {
        v.play(60, !block);
        for (int i = 3; i < 256; i += 4)
            aux += std::pow(v.out[i] / 2147483648., 2);
    }
    assert(aux / (160 * 64) > .01);
    v.p[0] = 21;
    v.p[1] = 40;
    auto tail = [&](int start, int later) {
        double sum = 0;
        for (int block = 0; block < 760; ++block) {
            v.p[3] = block < 128 ? start : later;
            v.play(60, !block);
            if (block >= 690)
                for (int j = 2; j < 256; j += 4)
                    sum += std::pow(v.out[j] / 2147483648., 2);
        }
        return std::sqrt(sum / (70 * 64));
    };
    double full = tail(100, 100), mid = tail(50, 50);
    assert(full > .10 && full > 4 * mid && mid > .005);
    assert(tail(0, 0) < .0001 && tail(100, 0) < .0001);
    assert(tail(100, 100) == full);
    // A quiet excitation must give way to free decay at high pitches too.
    for (int note = 16; note < 120; note += 4)
        for (int t = 0; t <= 100; t += 10) {
            v.p[2] = t;
            for (int i = 0; i < 128; ++i) {
                v.play(note, !i);
                if (v.v.s.v[49]) break;
            }
            assert(v.v.s.v[49]);
        }
    fprintf(stderr, "Virtual analog AUX and live modal Damping passed\n");
}
// Compare both modal paths, including the state carried to the next block.
template<bool driven> static void checkRotation() {
    constexpr int n = twine24::N;
    u32 seed = 12345;
    auto draw = [&]() { seed = 1664525u * seed + 1013904223u; return seed >> 8; };
    int fast = 0, clipped = 0;
    for (int j = 0; j < 20000; ++j) {
        int a[n]{}, b[n]{}, src[n], sum = 0;
        const int shift = j % 15;
        for (int &v : src) {
            v = (int(draw() % 65535) - 32767) >> shift;
            sum += std::abs(v);
        }
        const u32 phase = draw() << 8;
        const int gain = j % 3 ? 32767 : 32720;
        const int c = mi::mul(mi::sinp(phase + 0x40000000u), gain);
        const int sn = mi::mul(mi::sinp(phase), gain);
        const int drive = driven ? int(draw() % 32769) - 16384 : 0;
        int x = int(draw() % 60001) - 30000, y = int(draw() % 60001) - 30000;
        int rx = x, ry = y;
        Voice::rotate<driven, true>(rx, ry, c, sn, drive, a, src);
        if (!Voice::safeRotation(x, y, c, sn, drive, (sum + n - 1) / n)) {
            ++clipped;
            continue;
        }
        ++fast;
        Voice::rotate<driven, false>(x, y, c, sn, drive, b, src);
        assert(x == rx && y == ry && std::equal(a, a + n, b));
    }
    assert(fast > 500 && clipped > 500);
}

void test() {
    checkRotation<true>();
    checkRotation<false>();
    levelTest();
    snareAuxTest();
    stereoOutputTest();
    physicalDecayTest();
    for (int model = 20; model <= 24; ++model)
        assert(!std::strcmp(twine24::macros[(model - 1) * 3 + 2],
                            model <= 21 ? "Damp" : "Decay"));
    modelResponseTest();
    resonatorBoundsTest();
    fastPathTest();
    diffuserTest();
    fixedPointTest();
    nativeTest();
    pitchTest();
    speechTest();
    TestVoice a;
    std::set<uint64_t> sounds;
    for (int slot = 1; slot <= 24; slot++) {
        a.p[0] = slot;
        double rms = a.render(57, 240);
        fprintf(stderr, "%02d  %-19s %.5f\n", slot, twine24::titles[slot - 1], rms);
        uint64_t signature = 0;
        for (int j = 0; j < 120; j++) {
            a.play(57, j == 0);
            for (int i : a.out)
                signature = signature * 31 + u32(i);
        }
        sounds.insert(signature);
        assert(rms > .0001);
        int baseline[256];
        a.play(57, true);
        std::memcpy(baseline, a.out, sizeof(baseline));
        a.play(57);
        a.play(57, true);
        assert(std::memcmp(baseline, a.out, sizeof(baseline)) == 0);
    }
    assert(sounds.size() == 24);
    int silent = 0;
    double minRms = 1;
    for (int j = 0; j < 96; j++) {
        a.p[0] = 3 + j / 32;
        int h = 0;
        while (h < 100 && twine24::patch(a.p[0] - 1, h) != j)
            ++h;
        assert(twine24::patch(a.p[0] - 1, h) == j);
        a.p[1] = h;
        double rms = a.render(60, 690);
        minRms = std::min(rms, minRms);
        if (rms < .0001) {
            fprintf(stderr, "Silent DX patch %d (%s) %.6f\n", j, twine24::patch_names[j], rms);
            ++silent;
        }
    }
    fprintf(stderr, "DX min RMS %.6f, silent %d\n", minRms, silent);
    assert(!silent);
    u32 seed = 1;
    auto draw = [&]() {
        seed = seed * 1664525 + 1013904223;
        return seed >> 12;
    };
    for (int slot = 1; slot <= 24; slot++) {
        a.p[0] = slot;
        for (int i = 0; i < 6000; i++) {
            for (int j = 1; j < 8; j++) {
                int top = j == 6 ? 48 : 100;
                a.p[j] = i < 128 ? ((i >> (j - 1)) & 1) * top : int(draw() % (top + 1));
            }
            a.play(draw() % 128, i % 71 == 0, draw() % 128, i % 71 == 44);
            if (!a.p[5])
                for (int k = 1; k < 128; k++)
                    assert(a.out[2 * k + 1] == a.out[2 * k]);
        }
    }
    fprintf(stderr, "24 model renders, 96 presets, 144000 modulation blocks, voice bytes %zu\n",
            sizeof(Voice));
}
int main(int argc, char **argv) {
    const bool hold = argc == 2 && !std::strcmp(argv[1], "hold");
    const int frames = hold ? 4 * 44100 : 44100;
    if (argc == 1) {
        test();
        return 0;
    }
    TestVoice a;
    int note;
    while (scanf("%d%d%d%d%d", a.p, &note, a.p + 1, a.p + 2, a.p + 3) == 5) {
        for (int i = 0; i < frames; i += 64) {
            a.play(note, !i, 127, !hold && i == 39680);
            for (int j = 0; j < std::min(64, frames - i); j++) {
                short x[2] = {short(a.out[4 * j + 2] >> 16), short(a.out[4 * j + 3] >> 16)};
                fwrite(x, sizeof(x), 1, stdout);
            }
        }
    }
}
