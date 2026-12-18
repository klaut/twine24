#pragma once
// Parameter illustrations on the display thread. No oscillator reads, scope
// buffer, animation clock or work in render(). Colours follow encoder order.
namespace twine24 {
static const unsigned accent[] = {OP1F_COLOUR(108, 177, 246), OP1F_COLOUR(232, 164, 78),
                                  OP1F_COLOUR(207, 213, 218), OP1F_COLOUR(255, 102, 57)};
static void bar(void *c, int x, int y, int w, int h, unsigned col) {
    if (w > 0 && h > 0) op1f_paint_box(c, x, y, w, h, col);
}
static void stroke(void *c, int x, int y, int xx, int yy, unsigned col, int w = 2) {
    op1f_paint_line(c, x, y, xx, yy, w, col);
}
// A shallow 20-pixel ramp needs at most twenty spans, independent of
// the oscillator's width. Use fixed-point endpoints shared by neighbours.
static void ramp(void *c, int x, int y, int end, bool up, unsigned col) {
    if (end - x <= 24) {
        stroke(c, x, up ? y : y - 20, end, up ? y - 20 : y, col);
        return;
    }
    const int step = (end - x) * 3277; // Q16 pixels per row
    int edge = 32768;
    int left = x;
    for (int i = 0; i < 20; ++i) {
        edge += step;
        const int right = x + (edge >> 16);
        bar(c, left, up ? y - 1 - i : y - 20 + i, right - left, 2, col);
        left = right;
    }
}
static void pulsePicture(void *c, int pulse) {
    // At the upper end of Pulse the oscillator synchronizes more than
    // once per period. Reset the schematic at each master edge.
    const int sync = pulse > 50 ? pulse - 50 : 0;
    const int period = 216 - 3 * sync;
    const int edge = sync ? period / 2 : mi::limit((pulse * 276 - 3160) >> 6, 3, 108);
    for (int x = 24; x < 456; x += 216) {
        for (int t = 0; t < 216; t += period) {
            int mid = mi::limit(t + edge, 0, 216), end = mi::limit(t + period, 0, 216);
            bar(c, x + t, 63, mid - t, 2, accent[2]);
            if (mid < 216) {
                bar(c, x + mid, 38, 2, 27, accent[2]);
                bar(c, x + mid, 38, end - mid, 2, accent[2]);
                if (x + end < 456) bar(c, x + end, 38, 2, 27, accent[2]);
            }
        }
    }
}
static void sawPicture(void *c, int detune, int saw) {
    // Anchor the two outer endpoints. Detuning separates the two centre
    // edges without pushing either trace off the screen. The upper
    // section of the Saw control adds a flat shoulder.
    const int rise = 108 + mi::limit(saw * 2, 0, 104);
    const int notch = mi::limit(saw - 66, 0, 34);
    for (int layer = 0; layer < 2; ++layer) {
        const int mid = layer ? 240 : 240 + 2 * (50 - detune);
        const int y = layer ? 107 : 111;
        const unsigned col = accent[layer ? 3 : 1];
        for (int i = 0; i < 2; ++i) {
            const int x = i ? mid : 24, end = i ? 456 : mid;
            const int peak = x + ((rise * (end - x) * 303 + 32768) >> 16);
            ramp(c, x, y, peak - notch, true, col);
            if (notch) bar(c, peak - notch, y - 20, notch, 2, col);
            ramp(c, peak, y, end, false, col);
        }
    }
}
static void modalPicture(void *c, const int *v) {
    // A comb of resonant modes. Structure spreads the partials, Bright
    // lifts the upper ones and Decay extends the time envelope at right.
    const int stretch = v[1] - 50;
    const int end = 298 + ((v[3] * 397) >> 8);
    int last = 0;
    bar(c, 247, 40, 1, 69, rule);
    for (int i = 0; i < 11; ++i) {
        const int x = 22 + i * 17 + ((stretch * i * i) >> 7);
        const int h = 60 - ((i * (100 - v[2]) * 13) >> 8) - ((i * 7) & 7);
        bar(c, x, 106 - h, 4, h, accent[1]);
        bar(c, x - 1, 101 - h, 6, 3, accent[2]);
    }
    bar(c, 268, 74, 193, 1, rule);
    for (int i = 0; i < 16; ++i) {
        int x = 268 + (((end - 268) * i) >> 4);
        int next = 268 + (((end - 268) * (i + 1)) >> 4);
        int h = ((15 - i) * (15 - i) * 39 + 128) >> 8;
        int y = (i & 1) ? -h : h;
        stroke(c, x, 74 + last, next, 74 + y, accent[3]);
        last = y;
    }
}

static const char *sceneLabel(int id, int k, bool shift) {
    static const char *const alt[] = {"AUX mix", "Width", "Tune", "Level"};
    if (shift) return alt[k];
    return k ? macros[(id - 1) * 3 + k - 1] : "Model";
}
static void level(void *c, int k, int n, bool shift) {
    const int x = 60 + k * 120;
    bar(c, x - 45, 156, 90, 3, rule);
    if (shift && k == 2) {
        const int d = ((n - 24) * 480) >> 8;
        bar(c, x + (d < 0 ? d : 0), 156, d < 0 ? -d : d, 3, accent[k]);
        bar(c, x - 1, 154, 2, 7, ink);
    } else {
        const int w = !shift && !k ? (n * 15 + 2) >> 2 : (n * 230 + 128) >> 8;
        bar(c, x - 45, 156, w, 3, accent[k]);
    }
}
// The display alternates two pictures. Remember only the values needed
// to repair a changed region on each. No display work on the audio thread.
struct SceneState {
    unsigned char values[8];
    const char *status;
    bool shifted;
    unsigned char hint;
};
static SceneState scenes[2];
static unsigned seen, since, focus;
static inline void endHint() {
    seen = lastTurn;
    focus = 0;
}
static unsigned turnFocus(unsigned ms, bool shift) {
    unsigned t = lastTurn;
    if (t != seen) {
        since = ms;
        seen = t;
        focus = 1 + (t & 7);
    }
    if (focus && (shift != (focus > 4) || ms - since >= (focus == 1 ? 500u : 600u))) focus = 0;
    return focus;
}
static void scene(void *c, const int *v, bool shift, const Op1fFrame *frame) {
    SceneState &old = scenes[op1f_frame_picture(frame) & 1];
    const bool held = op1f_frame_held(frame) != 0;
    const bool same = held && old.values[0] == v[0];
    op1f_page_hold(&CARD, 0);
    const char *status = shift ? nullptr : twine_meter::status(v[0]);
    const unsigned hint = turnFocus(frame->ms, shift);
    const bool layer = !same || shift != old.shifted;
    if (!same && held) bar(c, 0, 0, 480, 170, 0);
    if (!same || ((old.hint == 1) != (hint == 1))) {
        if (same) bar(c, 92, 5, 296, 22, 0);
        if (hint != 1) center(c, 240, 10, titles[v[0] - 1], ink, 2);
    }
    if (layer || status != old.status) {
        if (same) bar(c, 9, 4, 78, 22, 0);
        if (shift) {
            bar(c, 10, 6, 68, 19, ink);
            center(c, 44, 12, "SHIFT", 0, 1);
        } else
            op1f_paint_text(c, 12, 12, status, grey, 1);
    }
    if (hint) {
        int i = hint - 1;
        if (!same || old.hint != hint || old.values[i] != v[i]) {
            if (same) {
                if (old.hint > 1 && i)
                    bar(c, 172, 46, 136, 56, 0);
                else
                    bar(c, 8, 28, 464, 91, 0);
            }
            if (!i) {
                const char *name = v[0] == 9 ? "09 Virtual analog" : "21 Modal resonator";
                center(c, 240, 60, name, accent[0], 4);
            } else {
                char value[8];
                number(value, v[i] - (i == 6 ? 24 : 0));
                center(c, 240, 50, value, accent[i & 3], 6);
            }
        }
    } else {
        const bool rebuild = !same || old.hint;
        if (same && old.hint) bar(c, 8, 28, 464, 91, 0);
        bool pitch = rebuild || v[1] != old.values[1] || v[3] != old.values[3];
        bool pulse = rebuild || v[2] != old.values[2];
        if (v[0] == 9) {
            if (pulse) {
                if (!rebuild) bar(c, 23, 37, 436, 30, 0);
                pulsePicture(c, v[2]);
            }
            if (pitch) {
                if (!rebuild) bar(c, 23, 83, 436, 34, 0);
                sawPicture(c, v[1], v[3]);
            }
        } else if (pitch || pulse) {
            if (!rebuild) bar(c, 8, 28, 464, 91, 0);
            modalPicture(c, v);
        }
    }
    for (int i = 0; i < 4; ++i) {
        const int k = i + (shift ? 4 : 0);
        if (layer) {
            if (same) bar(c, 120 * i, 126, 120, 37, 0);
            center(c, 60 + 120 * i, 132, sceneLabel(v[0], i, shift), accent[i], 2);
        }
        if (layer || old.values[k] != v[k]) level(c, i, v[k], shift);
        old.values[i] = v[i];
        old.values[i + 4] = v[i + 4];
    }
    old.status = status;
    old.shifted = shift;
    old.hint = hint;
}
} // namespace twine24
