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
    const unsigned steps[] = {6370030, 9544261, 12740059, 16051469, 19088521, 25480119};
    b.bytes = sizeof(b);
    b.frames = 128;
    b.rate = 88200;
    b.out = audio;
    for (int m = 1; m <= 24; ++m) {
        int settings[8] = {m, 50, 50, 50, 0, 0, 24, 95};
        b.values = settings;
        for (int j = 0; j < ((m == 19 || m == 23) ? 288 : 64); ++j) {
            int phase = j & 63;
            if (j >= 24) {
                settings[1] = ((j * 5) & 63) + 18;
                settings[2] = ((j * 7) & 63) + 18;
                settings[3] = 100 - phase;
                settings[4] = (phase >= 32) ? 49 : 0;
                settings[5] = (phase >= 48) ? 100 : 0;
            }
            unsigned block = 0;
            for (int i = 0; i < 6; ++i) {
                b.voice = i;
                b.state = slots[i];
                b.step = steps[i];
                b.velocity = (92 + i * 5) << 24;
                b.events = !j                         ? OP1F_VOICE_BEGINS | OP1F_VOICE_FRESH
                           : (phase & 31) == 0        ? OP1F_VOICE_BEGINS
                           : (phase & 31) == (18 + i) ? OP1F_VOICE_ENDS
                                                      : 0;
                unsigned t = stamp();
                render(&b);
                block += stamp() - t;
                emit_block(audio);
            }
            // Time only the six voice calls, excluding sample export.
            unsigned *stats = results + (m - 1) * 6 + (settings[4] || settings[5] ? 3 : 0);
            stats[0] += block;
            if (block > stats[1]) stats[1] = block;
            ++stats[2];
            meter_end(nullptr);
        }
    }
}
