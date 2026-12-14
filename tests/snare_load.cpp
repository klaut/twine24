// Six Field voices. Match the controls of the v12 and v13 reports. Pitch, velocities
// and note spacing are test inputs because the report does not log notes.
#ifdef __bfin__
#include "build_r6e_card.h"
extern "C" void meter_end(const Op1fBlock *) __asm__("meter_end");
extern "C" void render(const Op1fVoiceBlock *) __asm__("render");
alignas(32) static int slots[6][4496];
static int audio[256];
static Op1fVoiceBlock block;
static inline unsigned stamp() {
    unsigned t;
    asm volatile("%0 = CYCLES;" : "=d"(t) : : "memory");
    return t;
}
#else
#include "twine24.h"
#include <cstdio>
static twine24::Voice slots[6];
static int audio[256];
static unsigned stamp() { return 0; }
#endif
#ifdef TRACE_PCM
#ifdef __bfin__
extern "C" void emit_block(const int *);
#else
static void emit_block(const int *samples) { std::fwrite(samples, sizeof(int), 256, stdout); }
#endif
#endif
static int p[8];
extern "C" {
unsigned results[60][8];
}
extern "C" void measure() {
    const unsigned steps[] = {6370030, 9544261, 12740059, 16051469, 19088521, 25480119};
#ifdef __bfin__
    block.bytes = sizeof(block);
    block.frames = 128;
    block.rate = 88200;
    block.velocity = 112 << 24;
    block.values = p;
    block.out = audio;
#endif
    for (int mode = 0; mode < 12; mode++) {
        p[0] = 23;
        p[1] = 50;
        p[2] = 40;
        p[3] = 100;
        p[4] = 49;
        p[5] = 0;
        p[6] = 24;
        p[7] = 94;
        if (mode == 3) {
            p[2] = p[3] = 50;
            p[4] = 0;
            p[7] = 95;
        }
        if (mode == 4) {
            p[1] = 83;
            p[2] = 100;
            p[4] = 42;
            p[5] = 100;
        }
        if (mode >= 7) {
            p[4] = 0;
            p[7] = 88;
            if (mode == 9) {
                p[2] = 42;
                p[3] = 50;
                p[7] = 95;
            }
        }
        unsigned rng = 123u, hash = 2166136261u, total = 0, sustained = 0, peak = 0, single = 0,
                 worst8[8] = {};
        for (int k = 0; k < 288; ++k) {
            unsigned sum = 0;
            if (mode == 5)
                p[2] = k < 120 ? 40 : k < 150 ? 100 : k < 202 ? k - 101 : k - 202;
            if (mode == 6)
                for (int j = 1; j < 7; ++j) {
                    rng = rng * 1664525u + 1013904223u;
                    p[j] = int(((rng >> 16) * (j == 6 ? 49 : 101)) >> 16);
                }
            if (mode == 10)
                p[4] = k < 55 || (k >= 94 && k < 140) ? 0 : 100;
            if (mode == 11)
                p[5] = k < 42 ? 0 : k < 142 ? k - 42 : ((k & 7) ? 0 : 100);
            for (int v = 0; v < 6; v++) {
                int start = mode == 7 ? (v / 2) * 26 : (mode == 1 || mode >= 8) ? 0 : v * 7;
                if (k < start)
                    continue;
                bool hit = k == start || (k == 160 && v == 5) || (mode == 6 && (k & 15) == 0);
                if (mode == 8 && (k & 31) == 0)
                    hit = true;
                bool end = k == start + 42 && v < 4;
                unsigned step = mode == 2   ? steps[v] / 4
                                : mode == 6 ? (rng >> 3) + 1000000u
                                            : steps[v];
#ifdef __bfin__
                block.events = (hit ? OP1F_VOICE_BEGINS : 0) | (k == start ? OP1F_VOICE_FRESH : 0) |
                               (end ? OP1F_VOICE_ENDS : 0);
                block.voice = v;
                block.state = slots[v];
                block.step = step;
#endif
                unsigned begin = stamp();
#ifdef __bfin__
                render(&block);
#else
                slots[v].block(audio, step, p, hit, k == start, end, 112);
#endif
                unsigned elapsed = stamp() - begin;
                if (single < elapsed)
                    single = elapsed;
                sum += elapsed;
#ifdef TRACE_PCM
                emit_block(audio);
#endif
                for (int j = 0; j < 256; ++j)
                    hash = (hash ^ unsigned(audio[j])) * 16777619u;
            }
#ifdef __bfin__
            unsigned begin = stamp();
            meter_end(nullptr);
            sum += stamp() - begin;
#endif
            if (k >= 64)
                total += sum;
            if (k >= 65 && k < 160 && sustained < sum)
                sustained = sum;
            if (sum > peak)
                peak = sum;
            for (int j = 0; j < 8; ++j)
                if (sum > worst8[j]) {
                    unsigned t = worst8[j];
                    worst8[j] = sum;
                    sum = t;
                }
        }
        unsigned *r = results[mode];
        r[0] = mode;
        r[1] = total;
        r[2] = peak;
        r[3] = sustained;
        r[4] = worst8[7];
        r[5] = single;
        r[6] = hash;
        r[7] = 0;
    }
}
#ifndef __bfin__
int main() {
    measure();
    return fwrite(results, sizeof(results), 1, stdout) == 1 ? 0 : 1;
}
#endif
