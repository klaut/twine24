// The manual plays the same single voice twice, with a short listening fade.
// Each new clip has fresh state. There is no Field mixer, T2, effect or LFO.
#include <cmath>
#include <cstdio>
#include <cassert>
#include <cstdint>
#include <algorithm>
#include "twine24.h"
int main() {
    int id, h, t, m, note;
    while (scanf("%d%d%d%d%d", &id, &h, &t, &m, &note)==5) {
        twine24::Voice v{};
        unsigned step = unsigned(std::round(440. * std::exp2((note - 69.) / 12) * 4294967296. / 88200));
        int p[] = {id,h,t,m,0,0,24,95};
        // Four strikes on one voice for the arpeggiator. Two hits for drums.
        int repeat = id == 8 ? 378 : id >= 22 ? 756 : 1512;
        for (int k=0; k<1512; ++k) {
            int out[256];
            v.block(out,step,p,k%repeat==0,k==0,false,120);
            for(int j=0;j<64;++j) {
                int pos=(k%repeat)*64+j;
                double env=std::min({1., (pos+1)/44.,(repeat*64-1-pos)/2205.});
                int16_t s=int16_t(std::round((out[4*j+2]/65536.)*.66*env));
                fwrite(&s,2,1,stdout);
            }
        }
    }
}
