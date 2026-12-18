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
// Draw the two sources of OUT from the same read-only tables the voices
// use. Each row spans two master periods. Below -12 semitones widen the
// window just enough to keep a complete cycle of the slower saw in view.
// Q12 frequency ratio to one Q32 phase step per pixel, 216 pixels per period.
static unsigned plotStep(unsigned ratio) {
    // ceil(2^20 / 216 * ratio) to within one phase unit. Even the
    // discontinuity in a notched saw lands in its correct column.
    return 4854u * ratio + ((531u * ratio + 1023u) >> 10);
}
static unsigned pulseStep(int h) { return plotStep(mi::limit(detune[100 - h] >> 1, 4096, 16384)); }
static void pulsePicture(void *c, int h, int t) {
    const int timbre = mi::percent(t);
    const unsigned width = mi::limit(mi::mul(timbre, 42598) - 4915, 164, 16384);
    const unsigned sync = sync_ratio[mi::limit(2 * t - 100, 0, 100)];
    const int height = (mi::limit(timbre * 8, 0, 32767) * 13 + 16384) >> 15;
    const unsigned step = pulseStep(h);
    int left = 24, y = 51 + height;
    unsigned phase = 0;
    for (int x = 25; x < 456; ++x) {
        phase += step;
        const unsigned slave = (phase >> 12) * sync;
        int next = (slave >> 17) < width ? 51 + height : 51 - height;
        if (next == y) continue;
        bar(c, left, y, x - left, 2, accent[2]);
        bar(c, x - 1, 51 - height, 2, 2 * height + 2, accent[2]);
        left = x;
        y = next;
    }
    bar(c, left, y, 456 - left, 2, accent[2]);
}
static void sawPicture(void *c, int h, int m) {
    // Below 48 the rows include the change of slope near the peak.
    // Higher up the notch starts at the same sample as in Voice::analog.
    const short *row = m < 48 ? variable_saw + 257 * m : saw_ramp;
    const unsigned edge = m < 48 ? 256 : saw_edge[m - 48];
    const int gain = mi::limit((32767 - mi::percent(m)) * 8, 655, 32767);
    const unsigned step = plotStep(mi::limit(detune[h], 2048, 32767));
    // Coalesce adjacent samples on the same scanline. No scope buffer,
    // voice access, or redraw on a keypress.
    int left = 24, y = 96 - ((row[0] * gain + (1 << 24)) >> 25);
    unsigned phase = 0;
    for (int x = 25; x < 456; ++x) {
        phase += step;
        const unsigned k = phase >> 24;
        const int value = k < edge ? row[k] : 19114;
        const int next = 96 - ((value * gain + (1 << 24)) >> 25);
        if (next == y) continue;
        bar(c, left, y, x - left, 2, accent[3]);
        if (next > y + 1) bar(c, x - 1, y, 2, next - y + 2, accent[3]);
        if (next < y - 1) bar(c, x - 1, next, 2, y - next + 2, accent[3]);
        left = x;
        y = next;
    }
    bar(c, left, y, 456 - left, 2, accent[3]);
}
static void modalPicture(void *c, const int *v) {
    // A comb of resonant modes. Structure spreads the partials, Bright
    // lifts the upper ones and Decay extends the time envelope at right.
    const int bright = v[2], decay = v[3];
    bar(c, 247, 40, 1, 69, rule);
    for (int i = 0; i < 11; ++i) {
        const int x = 22 + i * 10 + ((v[1] * i * i * 3) >> 8);
        const int h = mi::limit(61 - ((i * (100 - bright) * 21) >> 8) - ((i * 7) & 7), 2, 61);
        bar(c, x, 106 - h, 5, h, accent[1]);
        bar(c, x - 1, 101 - h, 7, 3, accent[2]);
    }
    // Fixed time axis. Only the falloff changes when the tail gets longer.
    bar(c, 268, 74, 193, 1, rule);
    int amplitude = 34 << 8, last = 0;
    for (int i = 0; i < 16; ++i) {
        int x = 268 + 12 * i;
        int h = (amplitude + 128) >> 8;
        int y = (i & 1) ? -h : h;
        stroke(c, x, 74 + last, x + 12, 74 + y, accent[3]);
        if (!y) break;
        last = y;
        amplitude = (amplitude * (50 + 2 * decay)) >> 8;
    }
}
// Shift replaces the instrument with its four output controls. These
// are settings, not audio meters. Only the edited column is repainted.
static void outputPicture(void *c, int i, int n) {
    const int x = 60 + 120 * i;
    const unsigned col = accent[i];
    if (!i) {
        // Crossfade between OUT and AUX, before stereo separation.
        for (int side = 0; side < 2; ++side) {
            int mid = x + (side ? 25 : -25);
            int height = (side ? n : 100 - n) * 54;
            height = (height * 328 + 16384) >> 15;
            bar(c, mid - 16, 35, 32, 55, rule);
            bar(c, mid - 16, 90 - height, 32, height, side ? col : ink);
            center(c, mid, 98, side ? "AUX" : "OUT", side ? col : ink, 2);
        }
    } else if (i == 1) {
        // Two speakers together in mono and apart at full width.
        int spread = 8 + ((n * 75 + 128) >> 8);
        for (int sign = -1; sign <= 1; sign += 2) {
            int a = x + sign * spread;
            bar(c, a - 4, 60, 9, 28, col);
            for (int k = 0; k < 5; ++k)
                bar(c, a + sign * (4 + 2 * k) - 1, 60 - 2 * k, 2, 28 + 4 * k, col);
        }
        bar(c, x - spread + 6, 73, 2 * spread - 12, 2, rule);
    } else if (i == 2) {
        // Use the audio engine's semitone table to space the cycles.
        const unsigned step = speed[n] * 5u;
        int prior = 74;
        for (unsigned j = 1; j <= 48; ++j) {
            int y = 74 - ((sine[((j * step) >> 8) & 511] * 22) >> 15);
            stroke(c, x - 48 + 2 * j - 2, prior, x - 48 + 2 * j, y, col);
            prior = y;
        }
    } else {
        // Fill a rising volume wedge from left to right.
        for (int j = 0; j < 10; ++j) {
            int height = 7 + 6 * j;
            int filled = mi::limit(n - 10 * j, 0, 10);
            bar(c, x - 43 + 9 * j, 106 - height, 6, height, rule);
            int h = (height * filled * 3277 + 16384) >> 15;
            bar(c, x - 43 + 9 * j, 106 - h, 6, h, col);
        }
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
    // Keep the model picture visible during a manual sweep.
    const unsigned touch = turnFocus(frame->ms, shift);
    const unsigned hint = touch == 1;
    const unsigned previous = old.hint == 1;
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
        if (!same || !previous) {
            if (same) bar(c, 8, 28, 464, 92, 0);
            const char *name = v[0] == 9 ? "09 Virtual analog" : "21 Modal resonator";
            center(c, 240, 60, name, accent[0], 4);
        }
    } else if (shift) {
        for (int i = 0; i < 4; ++i) {
            if (!layer && old.values[4 + i] == v[4 + i]) continue;
            if (same) bar(c, 120 * i, 28, 120, 92, 0);
            outputPicture(c, i, v[4 + i]);
        }
    } else {
        const bool rebuild = layer || previous;
        if (same && rebuild) bar(c, 8, 28, 464, 92, 0);
        bool pitch = rebuild || v[1] != old.values[1] || v[3] != old.values[3];
        bool pulse = rebuild || v[2] != old.values[2];
        if (v[0] == 9) {
            if (pulse || (v[1] != old.values[1] && pulseStep(v[1]) != pulseStep(old.values[1]))) {
                if (!rebuild) bar(c, 23, 37, 436, 30, 0);
                pulsePicture(c, v[1], v[2]);
            }
            if (pitch) {
                if (!rebuild) bar(c, 23, 75, 436, 39, 0);
                sawPicture(c, v[1], v[3]);
            }
        } else if (pitch || pulse) {
            if (!rebuild) bar(c, 8, 28, 464, 91, 0);
            modalPicture(c, v);
        }
    }
    for (int i = 0; i < 4; ++i) {
        const int k = i + (shift ? 4 : 0);
        const bool val = touch > 1 && int(touch) == k + 1;
        const bool was = old.hint > 1 && old.hint == i + (old.shifted ? 5 : 1);
        if (layer || was != val || (val && old.values[k] != v[k])) {
            if (same) bar(c, 120 * i, 125, 120, 28, 0);
            if (val) {
                char value[8];
                number(value, v[k] - (k == 6 ? 24 : 0));
                center(c, 60 + 120 * i, 127, value, accent[i], 3);
            } else
                center(c, 60 + 120 * i, 132, sceneLabel(v[0], i, shift), accent[i], 2);
        }
        if (same && layer) bar(c, 120 * i, 153, 120, 9, 0);
        if (layer || old.values[k] != v[k]) level(c, i, v[k], shift);
        old.values[i] = v[i];
        old.values[i + 4] = v[i + 4];
    }
    old.status = status;
    old.shifted = shift;
    old.hint = touch;
}
} // namespace twine24
