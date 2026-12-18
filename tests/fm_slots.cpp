// Three different FM presets per block. Exercise all 96 patches at
// changing velocities, live Bright and Speed, retriggers and releases.
#include "build_r6e_card.h"
extern "C" void meter_end(const Op1fBlock *) __asm__("meter_end");
extern "C" void render(const Op1fVoiceBlock *) __asm__("render");
extern "C" void emit_block(const int *);
extern "C" {
unsigned results[480];
}
alignas(32) static int slots[3][4496];
static int audio[256];
static Op1fVoiceBlock b;
static unsigned stamp() {
    unsigned t;
    asm volatile("%0 = CYCLES;" : "=d"(t) : : "memory");
    return t;
}
extern "C" void measure() {
    static const unsigned ids[] = {5, 7, 0};
    static const unsigned steps[] = {3185244, 12807173, 28582554};
    static const int selector[] = {0, 4, 7, 10, 13, 16, 19, 22, 25, 28, 31, 34, 37, 40, 43, 46, 50, 53, 56, 59, 62, 65, 68, 71, 74, 77, 80, 83, 86, 89, 92, 95};
    int p[8] = {3,0,0,0,0,0,24,95};
    b.bytes = sizeof(b);
    b.frames = 128;
    b.rate = 88200;
    b.values = p;
    b.out = audio;
    for (int k = 0; k < 32; ++k) {
        for (int t = 0; t < 48; ++t) {
            for (int row = 0; row < 3; ++row) {
                p[0] = 3 + row;
                p[1] = selector[k];
                p[2] = ((t*13 + row*42) & 127) * 100 >> 7;
                p[3] = 100 - ((t*17 + row*9) & 63);
                p[4] = t & 8 ? 75 : 0;
                p[5] = t & 16 ? 100 : 0;
                b.step = steps[row] + 128001*k;
                b.slot = ids[row];
                b.state = slots[row];
                b.velocity = (unsigned(1+40*row+((k+t)&31))) << 24;
                b.events = !t ? 5 : t==24 ? 1 : t==8 || t==36 ? 2 : 0;
                unsigned *rec = results + (row * 32 + k) * 3;
                unsigned before = stamp();
                render(&b);
                unsigned cost = stamp() - before;
                rec[0] += cost;
                if (cost > rec[1]) rec[1] = cost;
                if (t == 0) rec[2] = cost;
                emit_block(audio);
            }
            meter_end(nullptr);
        }
    }
}
