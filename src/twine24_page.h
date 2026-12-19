#pragma once
// The T1 canvas, palette and type follow Open Field's Pluck example.
// Paint only from draw(). No per-voice display work or pixel buffers.
namespace twine24 {
constexpr unsigned ink = OP1F_COLOUR(205, 208, 194);
constexpr unsigned grey = OP1F_COLOUR(162, 164, 166);
constexpr unsigned rule = OP1F_COLOUR(55, 61, 66);
constexpr unsigned dialColour[4] = {OP1F_COLOUR(60, 96, 135), OP1F_COLOUR(138, 101, 60), grey,
                                    OP1F_COLOUR(229, 40, 23)};
static void dial(void *c, int x, int v, int angle, int index, bool reverse) {
    const unsigned col = dialColour[index];
    // The pointer follows the knob. The coloured arc shows the amount.
    const unsigned left = reverse ? rule : col;
    const unsigned right = reverse ? col : rule;
    // 270 degree scale, clockwise from the lower left.
    const int cy = 74;
    int px = 0, py = 0;
    for (int i = 0; i <= 48; i++) {
        unsigned phase = (320 + i * 8) & 511;
        int dx = sine[phase], dy = -sine[(phase + 128) & 511];
        int xx = x + ((dx * 30 + 16384) >> 15), yy = cy + ((dy * 30 + 16384) >> 15);
        if (i)
            op1f_paint_line(c, px, py, xx, yy, 3, i <= angle ? left : right);
        if (!(i & 3)) {
            int len = (i == 0 || i == 12 || i == 24 || i == 36 || i == 48) ? 3 : 1;
            op1f_paint_line(c, x + ((dx * 35 + 16384) >> 15), cy + ((dy * 35 + 16384) >> 15),
                            x + ((dx * (35 + len) + 16384) >> 15),
                            cy + ((dy * (35 + len) + 16384) >> 15), 1, grey);
        }
        px = xx;
        py = yy;
    }
    unsigned phase = (320 + angle * 8) & 511;
    int dx = sine[phase], dy = -sine[(phase + 128) & 511];
    op1f_paint_line(c, x + ((dx * 23 + 16384) >> 15), cy + ((dy * 23 + 16384) >> 15),
                    x + ((dx * 33 + 16384) >> 15), cy + ((dy * 33 + 16384) >> 15), 4, col);
    char value[8];
    number(value, v);
    center(c, x, cy - 7, value, ink, 2);
}
// The readout is an individual voice's DSP time in cycles, since boot.
// Keep decimal formatting on the screen thread. A dash means no calls.
static void peakText(char *digits, unsigned value) {
    if (!value) {
        digits[0] = '-';
        digits[1] = 0;
        return;
    }
    if (value > 999999) {
        digits[0] = '>';
        digits[1] = '1';
        digits[2] = 'M';
        digits[3] = 0;
        return;
    }
    static const unsigned scale[] = {100000, 10000, 1000, 100, 10, 1};
    bool started = false;
    for (unsigned unit : scale) {
        char digit = '0';
        while (value >= unit) {
            value -= unit;
            ++digit;
        }
        if (digit != '0' || started) {
            *digits++ = digit;
            started = true;
        }
    }
    *digits = 0;
}
} // namespace twine24
#include "play_screens.h"
namespace twine24 {
static bool visual;
static void paintPage(void *c, unsigned where, unsigned how, bool shift, const Op1fFrame *frame) {
    // Base 76 overlays its own name and "switched off" near the top.
    // Leave that area clear even when the player changes model.
    if (how & OP1F_SHOWN_OFF) {
        endHint();
        if (op1f_frame_held(frame)) op1f_paint_box(c, 0, 0, 480, 212, 0);
        scenes[op1f_frame_picture(frame) & 1].values[0] = 0;
        char p[8], s[8];
        peakText(p, twine_meter::peak(19));
        peakText(s, twine_meter::peak(23));
        center(c, 240, 78, "PEAK CYCLES PER VOICE  /  SINCE START", grey, 1);
        center(c, 120, 103, "Particles", dialColour[0], 1);
        center(c, 360, 103, "Snare", dialColour[1], 1);
        center(c, 120, 119, p, ink, 2);
        center(c, 360, 119, s, ink, 2);
        center(c, 240, 151, "Save logs before restarting", grey, 1);
        return;
    }
    int v[8];
    for (int i = 0; i < 8; i++) {
        int n = knobs[i].start;
        op1f_param_heard(&CARD, 0, where, i, &n);
        v[i] = mi::limit(n, i ? 0 : 1, knobs[i].top);
    }
    int id = v[0] - 1;
    if (visual) {
        scene(c, v, shift, frame);
        return;
    }
    endHint();
    // The previous frame may have requested a retained picture.
    scenes[op1f_frame_picture(frame) & 1].values[0] = 0;
    if (op1f_frame_held(frame))
        op1f_paint_box(c, 0, 0, 480, 212, 0);
    engineMark(c);
    if (shift) shiftMark(c);
    else {
        const char *status = twine_meter::status(id + 1);
        if (status[3]) {
            const char release[] = {status[0], status[1], status[2], 0};
            op1f_paint_text(c, 365, 6, release, grey, 1);
            op1f_paint_text(c, 365, 17, status + 4, grey, 1);
        } else op1f_paint_text(c, 365, 12, status, grey, 1);
    }
    modelTitle(c, id + 1);
    if (!shift) {
        if (id == 18 || id == 22) {
            char digits[8];
            peakText(digits, id == 18 ? twine_meter::peak(19) : twine_meter::peak(23));
            op1f_paint_text(c, 388, 12, "1V PK", grey, 1);
            center(c, 447, 12, digits, ink, 1);
        } else if (id >= 2 && id <= 4)
            center(c, 422, 12, patch_names[patch(id, v[1])], ink, 1);
        else
            for (int i = 0; i < 24; ++i) {
                int x = 389 + i * 3 + (i >> 3) * 4;
                op1f_paint_box(c, x, i == id ? 9 : 13, 2, i == id ? 13 : 5,
                               i == id  ? ink
                               : i < id ? dialColour[0]
                                        : rule);
            }
    }
    // Open Field already routes the encoders. Follow the frame's Shift
    // flag so the large controls always show what a turn would change.
    static const char *const shifted[] = {"AUX mix", "Width", "Tune", "Level"};
    op1f_paint_box(c, 16, 134, 448, 1, rule);
    for (int i = 0; i < 4; i++) {
        int x = 60 + 120 * i;
        const char *primary = primaryLabel(v[0], i, v[1]);
        const Choice reading = choice(v[0], i, v[i], v[1]);
        int normal = reading.number, alt = v[i + 4];
        int shownAlt = alt - (i == 2 ? 24 : 0);
        const bool reverse = !shift && i == 3 && dampModel(v[0]);
        int angle;
        if (shift && i == 2)
            angle = alt; // 49 dial positions for -24 to +24 semitones
        else if (!shift && !i)
            angle = ((id * 48 + 11) * 2850) >> 16;
        else
            angle = (((shift ? alt : reverse ? v[i] : reading.position()) * 48 + 50) * 5243) >> 19;
        dial(c, x, shift ? shownAlt : normal, angle, i, reverse);
        center(c, x, 110, shift ? shifted[i] : primary, shift ? ink : grey, 2);

        char label[8];
        number(label, shift ? normal : shownAlt);
        if (shift) {
            // Keep the original settings legible, in the same columns.
            op1f_paint_text(c, x - 47, 147, primary, grey, 1);
            center(c, x + 30, 144, label, grey, 2);
        } else {
            op1f_paint_line(c, x - 41, 150, x - 37, 146, 2, dialColour[i]);
            op1f_paint_line(c, x - 37, 146, x - 33, 150, 2, dialColour[i]);
            op1f_paint_box(c, x - 37, 147, 2, 8, dialColour[i]);
            op1f_paint_text(c, x - 26, 147, knobs[4 + i].label, grey, 1);
            center(c, x + 29, 144, label, ink, 2);
        }
    }
}
} // namespace twine24
