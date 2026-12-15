#include "build_r6e_card.h"
extern "C" void meter_end(const Op1fBlock *) __asm__("meter_end");
extern "C" void render(const Op1fVoiceBlock *) __asm__("render");
extern "C" void emit_block(const int *);
extern "C" {
unsigned results[480];
}
alignas(32) static int slots[6][4496];
static int audio[256];
static Op1fVoiceBlock b;
static unsigned stamp() {
    unsigned t;
    asm volatile("%0 = CYCLES;" : "=d"(t) : : "memory");
    return t;
}
extern "C" void measure() {
    const unsigned steps[] = {15150569, 19088521, 17005939, 11350103, 15150569, 19088521};
    b.bytes = sizeof(b);
    b.frames = 128;
    b.rate = 88200;
    b.out = audio;
    for (int pass = 0; pass < 4; ++pass) {
        int p[8] = {9, 50, 50, 50, 0, 0, 24, 95};
        b.values = p;
        unsigned *rec = results + pass * 6;
        for (int j = 0; j < 96; ++j) {
            if (pass == 1)
                p[2] = 32 + ((j * 5) & 31);
            if (pass >= 2) {
                p[1] = ((j * 11) & 127);
                if (p[1] > 100)
                    p[1] = 100;
                p[2] = ((j * 7) & 127);
                if (p[2] > 100)
                    p[2] = 100;
                p[3] = (j < 10) ? (j == 0 ? 0 : 103 - j * 3) : j;
                p[4] = (j & 16) ? 71 : 0;
                p[5] = (j & 32) ? 100 : 0;
                p[6] = (j & 8) ? 48 : 0;
            }
            unsigned sum = 0;
            for (int i = 0; i < 6; ++i) {
                b.voice = i;
                b.state = slots[i];
                b.step = pass == 3 ? steps[i] * 48 : steps[i];
                b.velocity = (92 + i * 5) << 24;
                b.events = !j                    ? OP1F_VOICE_BEGINS | OP1F_VOICE_FRESH
                           : j == 1 + i          ? OP1F_VOICE_ENDS
                           : (j == 48 && i == 0) ? OP1F_VOICE_BEGINS
                           : (j == 52 && i == 0) ? OP1F_VOICE_ENDS
                                                 : 0;
                unsigned before = stamp();
                render(&b);
                unsigned elapsed = stamp() - before;
                sum += elapsed;
                if (elapsed > rec[3])
                    rec[3] = elapsed;
                emit_block(audio);
            }
            unsigned before = stamp();
            meter_end(nullptr);
            sum += stamp() - before;
            if (sum > rec[0])
                rec[0] = sum;
            if (j >= 7 && (j < 48 || j > 52)) {
                if (sum > rec[1])
                    rec[1] = sum;
                rec[2] += sum;
                ++rec[4];
            }
        }
    }
}
