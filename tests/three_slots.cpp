#include "build_r6e_card.h"
extern "C" void meter_end(const Op1fBlock *) __asm__("meter_end");
extern "C" void render(const Op1fVoiceBlock *) __asm__("render");
extern "C" void emit_block(const int *);
extern "C" {
unsigned results[480];
}
// All three slots render within the same 128-frame block. Exercise
// simultaneous note-ons, releases and retriggers with surviving tails.
alignas(32) static int slots[3][6][4496];
static int audio[256];
static Op1fVoiceBlock b;
static unsigned stamp() {
    unsigned t;
    asm volatile("%0 = CYCLES;" : "=d"(t) : : "memory");
    return t;
}
extern "C" void measure() {
    static const unsigned ids[] = {5, 7, 0};
    static int patches[][3][8] = {
        {{1,73,54,9,0,0,24,95}, {4,0,47,56,0,0,24,95}, {21,25,45,71,0,0,24,95}},
        {{19,50,50,50,50,50,24,95}, {23,50,50,80,50,50,24,95}, {21,25,45,71,50,50,24,95}},
        {{9,50,50,50,0,0,24,95}, {9,40,66,10,40,50,24,90}, {9,25,45,71,20,55,24,85}}
    };
    static const unsigned steps[] = {3017588, 12807173, 28582554};
    static const int active[][3] = {{1,1,1},{1,3,2},{2,4,3},{6,6,6}};
    b.bytes = sizeof(b);
    b.frames = 128;
    b.rate = 88200;
    b.out = audio;
    for (int bank = 0; bank < 3; ++bank) {
        for (int pass = 0; pass < 4; ++pass) {
            unsigned *rec = results + (4*bank+pass)*6;
            for (int j=0; j<64; ++j) {
                unsigned sum=0;
                for (int row=0; row<3; ++row) {
                    b.slot=ids[row];
                    b.values=patches[bank][row];
                    for (int i=0; i<active[pass][row]; ++i) {
                        b.voice=i;
                        b.state=slots[row][i];
                        b.step=steps[row]+i*615212;
                        b.velocity=unsigned(60+row*13+i*5)<<24;
                        b.events=!j ? OP1F_VOICE_BEGINS | OP1F_VOICE_FRESH :
                                  j==2+i || (j==52 && !i) ? OP1F_VOICE_ENDS :
                                  j==36 && !i ? OP1F_VOICE_BEGINS : 0;
                        unsigned before=stamp();
                        render(&b);
                        unsigned elapsed=stamp()-before;
                        sum+=elapsed;
                        if (elapsed>rec[2]) rec[2]=elapsed;
                        emit_block(audio);
                    }
                }
                unsigned before=stamp();
                meter_end(nullptr);
                sum+=stamp()-before;
                rec[0]+=sum;
                if (sum>rec[1]) rec[1]=sum;
                if (sum>500000) ++rec[3];
                if (sum>522448) ++rec[4];
            }
        }
    }
}
