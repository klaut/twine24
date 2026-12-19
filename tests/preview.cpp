// Use the pinned base's actual RGB565 rasterizer on a desktop canvas.
// Only the 32-bit card ABI is replaced by the same stand-ins as field.cpp.
#define PREVIEW
#define OP1F_NAMED(x)
#define OP1F_BUILD_R1_CARD_H
#include "build_r6b_paint.cpp"
#include "field.cpp"
static unsigned short framebuffer[480 * 256];
extern "C" unsigned op1f_cards_calling() { return 1; }
extern "C" void *op1f_cards_canvas() { return framebuffer; }
#include "play_screens.inc"
int main(int argc, char **argv) {
    if (argc == 2 && !std::strcmp(argv[1], "--screens")) { compareScenes(); return 0; }
    displayOption = (argc == 2 && !std::strcmp(argv[1], "--classic")) ? 0 : 1;
    Op1fFrame frame = {40, &CARD, framebuffer, 0, 0};
    int mode;
    while (scanf("%d%d%d%d%d%d%d%d%d", &mode, values, values + 1, values + 2, values + 3, values + 4,
                 values + 5, values + 6, values + 7) == 9) {
        if (argc == 2 && !std::strcmp(argv[1], "--readings")) {
            for (int k = 1; k <= 3; ++k)
                std::printf("%d ", twine24::choice(values[0], k, values[k], values[1]).number);
            continue;
        }
        std::memset(framebuffer, 0, sizeof(framebuffer));
        // 0 T1, 1 Shift, 2 pending, 3 logged, 4 overload, 5 memory.
        // All diagnostic values in this illustration are synthetic.
        frame.shift = mode == 1;
        visible(0, OP1F_SHOWN_UP | (mode >= 4 ? OP1F_SHOWN_OFF : 0));
        unsigned i = values[0]-1;
        auto &meter=twine_meter::sums[i];
        auto &timer=twine_meter::timers[i];
        meter.calls = mode >= 2 && mode <= 4 ? 2 : 0;
        meter.one = meter.calls ? 42000 : 0;
        timer.logged = mode == 2 ? 1 : meter.calls;
        timer.sentAt = frame.ms;
        if(mode==4) twine_meter::sums[22].one = 48500;
        if(mode==5) twine_meter::sums[22].one = 0;
        draw(&frame);
        if(mode>=4) {
            // The base paints the two labels over the pack's reserved space.
            unsigned ink = OP1F_COLOUR(0xcd,0xd0,0xc2);
            center(framebuffer,240,12,"twine24",ink,3);
            center(framebuffer,240,44,mode==4?"switched off":"no room",ink,2);
        }
        for (int y = 0; y < (displayOption ? 224 : 170); y++)
            for (int x = 0; x < 480; x++) {
                unsigned v = framebuffer[(479 - x) * 256 + y];
                putchar((v >> 11) * 255 / 31);
                putchar(((v >> 5) & 63) * 255 / 63);
                putchar((v & 31) * 255 / 31);
            }
    }
}
