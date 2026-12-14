// Expand the factory LPC word stream using Plaits' own decoder at build time.
#include <cstdio>
#include "plaits/dsp/speech/lpc_speech_synth_words.h"
using namespace plaits;
int main() {
    static int workspace[4096];
    stmlib::BufferAllocator arena(workspace, sizeof(workspace));
    static LPCSpeechSynthWordBank bank;
    bank.Init(word_banks_, LPC_SPEECH_SYNTH_NUM_WORD_BANKS, &arena);
    for (int b = 0; b < LPC_SPEECH_SYNTH_NUM_WORD_BANKS; ++b) {
        bank.Load(b);
        int last = -1;
        for (int i = 0; i <= 100; ++i) {
            int first, end;
            bank.GetWordBoundaries(i * 0.01f, &first, &end);
            if (first == last)
                continue;
            if (first < 0 || end >= bank.num_frames())
                return 1;
            last = first;
            printf("word %d\n", b);
            for (int j = first; j <= end; ++j) {
                auto &f = bank.frames()[j];
                printf("%d %d %d %d %d %d %d %d %d %d %d %d\n", f.energy, f.period, f.k0, f.k1, f.k2,
                       f.k3, f.k4, f.k5, f.k6, f.k7, f.k8, f.k9);
            }
        }
    }
}
