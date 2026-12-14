// Build-time translation of Plaits' packed operator envelopes and modulation laws.
// The deployed pack needs no floating point or patch parser.
#include <algorithm>
#include <array>
#include <vector>
#include <cmath>
#include <cstdio>
#include "plaits/dsp/fm/envelope.h"
#include "plaits/resources.h"
using namespace plaits::fm;
template <typename T> struct Coefficients : T {
    void emit() {
        for (float x : this->increment_)
            printf("%d,", int(std::round(std::min(16.f, 64 * x) * 1048576)));
        for (float x : this->level_)
            printf("%d,", int(std::round(x * 1024)));
    }
};
static int q(float x) { return int(std::round(x)); }
int main() {
    puts("static const int dx_data[][98]={");
    for (int i = 0; i < 96; i++) {
        Patch p;
        p.Unpack(plaits::fm_patches_table[i >> 5] + 128 * (i & 31));
        auto &l = p.modulations;
        float d[2];
        LFODelay(l.delay, d);
        printf("{%d,%d,%d,%d,%d,%d,", q(LFOFrequency(l.rate) * 64. * 4294967296. / 44100),
               q(std::min(1., d[0] * 64. / 44100) * 32767),
               q(std::min(1., d[1] * 64. / 44100) * 32767), int(l.waveform),
               q(l.pitch_mod_depth * .01 * PitchModSensitivity(l.pitch_mod_sensitivity) * 1024),
               q(l.amp_mod_depth * 327.67));
        Coefficients<PitchEnvelope> pitch;
        pitch.Init();
        pitch.Set(p.pitch_envelope.rate, p.pitch_envelope.level);
        pitch.emit();
        for (auto &o : p.op) {
            int level = OperatorLevel(o.level);
            float r = FrequencyRatio(o);
            printf("%d,%d,%d,%d,%d,%d,", o.mode ? -q(r * 4294967296. / 44100) : q(4096 * r),
                   127 - level, o.velocity_sensitivity, o.rate_scaling,
                   q(AmpModSensitivity(o.amp_mod_sensitivity) * 32767),
                   o.keyboard_scaling.break_point);
            Coefficients<OperatorEnvelope> op;
            op.Init();
            op.Set(o.envelope.rate, o.envelope.level, level);
            op.emit();
        }
        puts("},");
    }
    puts("};\nstatic const unsigned char key_index[]={");
    std::vector<std::array<int, 33>> curves;
    for (int i = 0; i < 96; i++) {
        Patch p;
        p.Unpack(plaits::fm_patches_table[i >> 5] + 128 * (i & 31));
        for (auto &o : p.op) {
            std::array<int, 33> curve;
            for (int j = 0; j <= 128; j += 4)
                curve[j >> 2] = q(KeyboardScaling(j, o.keyboard_scaling) * 16);
            auto index = std::find(curves.begin(), curves.end(), curve) - curves.begin();
            if (index == curves.size())
                curves.push_back(curve);
            if (curves.size() > 256)
                return 1;
            printf("%d,", int(index));
        }
    }
    puts("};\nstatic const short dx_keys[][33]={");
    for (const auto &curve : curves) {
        printf("{");
        for (int v : curve)
            printf("%d,", v);
        puts("},");
    }
    puts("};\nstatic const short dx_velocity[]={");
    for (int i = 0; i < 128; i++)
        printf("%d,", q(NormalizeVelocity(std::min(.99999f, i / 127.f)) * 16));
    puts("};\nstatic const int dx_rate_scale[][8]={");
    for (int j = 0; j < 128; j++) {
        printf("{");
        for (int k = 0; k < 8; k++)
            printf("%d,", q(256 * RateScaling(j, k)));
        puts("},");
    }
    puts("};");
}
