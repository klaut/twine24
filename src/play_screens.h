#pragma once
#include "pack_mark.h"
// Parameter illustrations on the display thread. No oscillator reads, scope
// buffer, animation clock or work in render(). Colours follow encoder order.
namespace twine24 {
static const unsigned accent[] = {OP1F_COLOUR(108, 177, 246), OP1F_COLOUR(232, 164, 78),
                                  OP1F_COLOUR(207, 213, 218), OP1F_COLOUR(255, 102, 57)};
static void bar(void *c, int x, int y, int w, int h, unsigned col) {
    if (w > 0 && h > 0) op1f_paint_box(c, x, y, w, h, col);
}
static void stroke(void *c, int x, int y, int xx, int yy, unsigned col, int w = 2) {
    // A straight run of overlapping square pen stamps is a single box.
    if (x == xx || y == yy) {
        const int back = (w - 1) >> 1;
        bar(c, (x < xx ? x : xx) - back, (y < yy ? y : yy) - back,
            (x < xx ? xx - x : x - xx) + w, (y < yy ? yy - y : y - yy) + w, col);
    } else op1f_paint_line(c, x, y, xx, yy, w, col);
}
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
// The Field stores a position from 0 to 100. Only controls that
// actually select an item get a one-based number. Keep the position
// unchanged for presets, modulation and the audio thread.
struct Choice {
    int number, count;
    int position() const {
        if (!count) return number;
        const int last = count - 1;
        return int(Voice::divide((number - 1) * 100 + (last >> 1), last));
    }
};
// Plaits Morph increases sustain. Only the panel reads in units of damping.
// Keep the saved value, voice input and clockwise movement unchanged.
static bool dampModel(int model) { return model == 20 || model == 21; }
static Choice choice(int model, int knob, int raw, int harmonics) {
    if (knob == 3 && dampModel(model)) return {100 - raw, 0};
    if (knob == 1) {
        if (model >= 3 && model <= 5)
            return {1 + (patch(model - 1, raw) & 31), 32};
        if (model == 7 || model == 8 || model == 15)
            return {1 + Voice::selectStep(raw * 1122, 0, 10), 11};
    }
    if (model == 8 && knob == 2)
        return {1 + Voice::selectStep(raw * 1200, 0, 11), 12};
    if (model == 16 && (knob == 1 || knob == 3)) {
        const int bank = Voice::speechBank(percent(harmonics));
        if (bank >= 0) {
            if (knob == 1) return {bank + 1, 5};
            const int count = word_banks[bank + 1] - word_banks[bank];
            return {1 + mul(percent(raw), count), count};
        }
    }
    return {raw, 0};
}
// Only these columns can change scale when browsing with blue.
static unsigned selectorColumns(int model) {
    if (dampModel(model)) return 8;
    if (model == 16) return 2 | 8;
    if (model == 8) return 2 | 4;
    return ((model >= 3 && model <= 5) || model == 7 || model == 15) ? 2 : 0;
}
static const char *primaryLabel(int model, int knob, int harmonics) {
    if (model == 16 && (knob == 1 || knob == 3) && Voice::speechBank(percent(harmonics)) >= 0)
        return knob == 1 ? "Bank" : "Word";
    return knob ? macros[(model - 1) * 3 + knob - 1] : "Model";
}
static const char *sceneLabel(int id, int k, bool shift, int harmonics) {
    static const char *const alt[] = {"AUX mix", "Width", "Tune", "Level"};
    if (shift) return alt[k];
    return primaryLabel(id, k, harmonics);
}
static void level(void *c, int k, int n, bool shift) {
    const int x = 60 + k * 120;
    bar(c, x - 45, 205, 90, 4, rule);
    if (shift && k == 2) {
        const int d = ((n - 24) * 480) >> 8;
        bar(c, x + (d < 0 ? d : 0), 205, d < 0 ? -d : d, 4, accent[k]);
        bar(c, x - 1, 202, 2, 10, ink);
    } else {
        const int w = !shift && !k ? (n * 15 + 2) >> 2 : (n * 230 + 128) >> 8;
        bar(c, x - 45, 205, w, 4, accent[k]);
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
}

// Control illustrations based on the owner's Mutable Fields design boards.
// All paths occupy the 480 x 224 display. No audio buffers are sampled.
namespace twine24 {
// Use the engine's freestanding unsigned divide. Several curves cross zero.
static int ratioOf(int n, int d) {
    return n < 0 ? -int(Voice::divide(-n, d)) : int(Voice::divide(n, d));
}
static int sn(int a, int height) { return (sine[a & 511] * height) >> 15; }
static int positive(int n) { return n < 0 ? -n : n; }
static int noiseArt(unsigned &seed, int scale) {
    seed = seed * 1664525u + 1013904223u;
    return (int(seed >> 16) - 32768) * scale / 32768;
}
static void ellipse(void *c, int x, int y, int w, int h, unsigned col, int thickness = 1) {
    int dx = x, dy = y + h;
    for (int a = 16; a <= 512; a += 16) {
        int nx = x + sn(a, w), ny = y + sn(a + 128, h);
        stroke(c, dx, dy, nx, ny, col, thickness);
        dx = nx;
        dy = ny;
    }
}
static void disk(void *c, int x, int y, unsigned colour) {
    bar(c, x - 2, y - 3, 5, 7, colour);
    bar(c, x - 3, y - 2, 7, 5, colour);
}
// Each plot advances two pixels at a time. On steep slopes the SDK pen
// visits three columns, changing at the quarter and three-quarter points.
// Merge overlapping stamps in each column into one vertical run.
static void plotSegment(void *c, int x, int y, int end, unsigned col, int w) {
    int h = positive(end - y);
    if (h < 5) {
        stroke(c, x, y, x + 2, end, col, w);
        return;
    }
    int a = (h + 3) >> 2, b = (3 * h + 3) >> 2;
    int back = (w - 1) >> 1;
    x -= back;
    int top = y - back;
    bool up = end < y;
    op1f_paint_box(c, x, up ? top - a + 1 : top, w, a - 1 + w, col);
    op1f_paint_box(c, x + 1, up ? top - b + 1 : top + a, w, b - a - 1 + w, col);
    op1f_paint_box(c, x + 2, up ? end - back : top + b, w, h - b + w, col);
}
template <int width, class F> static void plot(void *c, int x, unsigned col, F fn, int weight = 2) {
    // Exact for every column up to 255 pixels. Move division out of the plot.
    static_assert(width > 0 && width < 256, "plot width");
    constexpr unsigned increment = (1024u * 65536 + width - 1) / width;
    int lx = x, ly = mi::limit(fn(0), 31, 119);
    for (int j = 2; j <= width; j += 2) {
        int y = mi::limit(fn(int((j * increment) >> 16)), 31, 119);
        plotSegment(c, lx, ly, y, col, weight);
        lx = x + j;
        ly = y;
    }
}
// Shade the frequencies that pass. The marker moves right for either filter.
static void filterCurve(void *c, int cutoff, bool highPass, int bottom = 106) {
    const int knee = 259 + (82 * cutoff + 50) / 100;
    const int dir = highPass ? 1 : -1;
    const int pass = highPass ? 353 : 247, stop = highPass ? 247 : 353;
    bar(c, 247, bottom, 107, 2, rule);
    for (int x = knee + 4 * dir; dir * (pass - x) >= 0; x += 5 * dir)
        bar(c, x, 49, 2, bottom - 49, rule);
    stroke(c, stop, bottom - 2, knee - 10 * dir, bottom - 2, accent[2]);
    stroke(c, knee - 10 * dir, bottom - 2, knee, 56, accent[2]);
    stroke(c, knee, 56, knee + 7 * dir, 46, accent[2]);
    stroke(c, knee + 7 * dir, 46, pass, 46, accent[2]);
    bar(c, knee, 56, 1, bottom - 54, accent[2]);
    disk(c, knee, 56, accent[2]);
}
// One bit per encoder. A turn or modulation can update any subset of the
// three illustrations without erasing the others.
enum : unsigned { Harmonics = 2, Timbre = 4, Morph = 8 };
static void kickPicture(void *c, int hitDrive, int tone, unsigned dirty) {
    if (dirty & Harmonics) {
        // The attack pitch bends quickly, then the resonator feeds back.
        // Past noon the bend stays put and the peaks flatten with drive.
        const int hit = mi::limit(hitDrive, 0, 50);
        const int drive = mi::limit(hitDrive - 50, 0, 50);
        const int gain = 21 + drive * (drive + 6) / 28;
        plot<188>(c, 34, accent[1], [&](int u) {
            const int start = mi::limit(512 - u, 0, 512);
            const int sweep = start * start * hit / 25600;
            const int wave = sn(u - sweep, gain + start * hit / 2048);
            return 75 - mi::limit(wave, -34, 34);
        });
    }
    if (dirty & Timbre) filterCurve(c, tone, false);
}
static void snarePicture(void *c, int snappy, int tone, unsigned dirty) {
    if (dirty & Harmonics) {
        // Give shell and wires separate traces so their balance stays visible.
        const int snap = mi::limit(mul(percent(snappy), 36045) - 1638, 0, 32767);
        const int shell = mul(35, 32767 - snap), wire = mul(38, snap);
        unsigned seed = 41;
        plot<88>(c, 34, accent[1], [&](int u) { return 75 - sn(u, shell); });
        plot<88>(c, 134, accent[1], [&](int) { return 75 + noiseArt(seed, wire); });
    }

    if (dirty & Timbre) {
        // Same five shell gains as snare(). Compress their range for the display.
        const int t = percent(tone);
        const int high = mi::limit(3 * t - 65535, 0, 32767);
        const int mixT = mi::limit(t + t / 2, 0, 32767);
        const int gains[] = {6144 + mul(18432, sq(32767 - mixT)) - mul(high, 2048),
                             614 + mul(8192, mixT) - mul(2867, high), high >> 3, sq(high) >> 3,
                             sq(sq(high)) >> 3};
        for (int j = 0; j < 5; ++j) {
            const int h = ratioOf(84 * gains[j], 6144 + gains[j]);
            const int x = 249 + j * 22;
            bar(c, x, 106, 14, 2, rule);
            if (h) bar(c, x, 108 - h, 14, h, accent[2]);
        }
    }
}
static void hatPicture(void *c, int noise, int cutoff, unsigned dirty) {
    if (dirty & Harmonics) {
        // Keep the sample positions fixed. Only the ochre knob roughens the trace.
        unsigned seed = 41;
        plot<188>(c, 34, accent[1], [&](int u) {
            const int metal = ((u & 128) ? 9 : -9) + ((u & 64) ? 4 : -4);
            return 75 + (metal * (100 - noise) + noiseArt(seed, 37) * noise) / 100;
        });
    }

    if (dirty & Timbre) filterCurve(c, cutoff, true);
}
static void drumDecayPicture(void *c, int decay) {
    // Draw the decay separately so even the shortest hit leaves both
    // the source and filter legible.
    bar(c, 376, 106, 94, 2, rule);
    const int span = 16 + decay + decay * decay / 25;
    plot<92>(c, 376, accent[3], [&](int u) {
        const int t = span + (u >> 1);
        return 106 - ratioOf(66 * span * span, t * t);
    });
}
static void filteredNoisePicture(void *c, int mode, int clock, int resonance, unsigned dirty) {
    if (dirty & Harmonics) {
        // The main output blends low-pass into band-pass, then into high-pass.
        // Hold the centre still as the low and high sides change level.
        auto response = [&](int u) {
            const int shelf = mi::limit(u < 512 ? 50 - mode : mode - 50, 0, 50);
            const int dist = (u - 512) / 8;
            const int r = dist * dist;
            return 86 - 46 * (shelf + ratioOf((50 - shelf) * 65536, 65536 + r * r)) / 50;
        };
        for (int j = 2; j < 188; j += 5) {
            const int y = response(j * 1024 / 188);
            if (y < 82) bar(c, 34 + j, y + 4, 2, 82 - y, rule);
        }
        plot<188>(c, 34, accent[1], response);
        auto tint = [&](int position) {
            const int w = mi::limit(50 - positive(mode - position), 0, 50);
            return OP1F_COLOUR(108 + w * 124 / 50, 121 + w * 43 / 50, 133 - w * 55 / 50);
        };
        center(c, 50, 96, "LP", tint(0), 2);
        center(c, 128, 96, "BP", tint(50), 2);
        center(c, 206, 96, "HP", tint(100), 2);
    }

    if (dirty & Timbre) {
        // One random level per clock tick. Keep the same sequence as it speeds up.
        const int rate = 360 + clock * 6 + clock * clock / 5;
        unsigned seed = 41;
        int x = 247, y = 75;
        for (int i = 1; x < 353; ++i) {
            const int next = mi::limit(247 + ratioOf(i * 10600, rate), x + 1, 353);
            const int level = 75 + noiseArt(seed, 32);
            if (i > 1) stroke(c, x, y, x, level, accent[2]);
            stroke(c, x, level, next, level, accent[2]);
            x = next;
            y = level;
        }
    }

    if (dirty & Morph) {
        // Resonance changes the height and width of the peak, independently of Mode.
        const int height = 17 + resonance / 2, width = 30 - resonance / 4;
        bar(c, 376, 108, 94, 2, rule);
        plot<92>(c, 376, accent[3], [&](int u) {
            const int dx = (u - 512) * 46 / 512;
            return 108 - ratioOf(height * width * width, width * width + dx * dx);
        });
        disk(c, 422, 108 - height, accent[3]);
    }
}
// Three independent, colour-coded areas. Show the gesture of each control
// at a fixed reference pitch rather than sampling the running audio voice.
static constexpr unsigned ghost = OP1F_COLOUR(90, 105, 115);

static void brightness(void *c, int b) {
    // Keep the fundamental and bring in the higher partials.
    for (int j = 0; j < 9; ++j) {
        const int h = mi::limit(67 - j * (108 - b) / 7, 3, 67);
        bar(c, 248 + j * 12, 108 - h, 8, h, accent[2]);
    }
}

static void filterPicture(void *c, int resonance, int cutoff, int shape, unsigned dirty) {
    if (dirty & Harmonics) {
        // Either end adds resonance. Moving right fades out the second stage.
        const int h = percent(resonance);
        const int stage = mi::limit(85197 - 4 * h, 0, 32767);
        const int peak = mi::limit((positive(h - 16384) - 4096) * 39 / 12288, 0, 39);
        const int slope = 60 - mul(stage, 44);
        bar(c, 34, 108, 189, 2, rule);
        plot<188>(c, 34, accent[1], [&](int u) {
            int x = (u - 460) / 5;
            return 108 - mi::limit(34 - ratioOf(x * 34, slope), 0, 34) - ratioOf(peak * 48, 48 + x * x);
        });
        disk(c, 118, 74 - peak, accent[1]);
    }
    if (dirty & Timbre) filterCurve(c, cutoff, false);
    if (dirty & Morph) {
        const int m = percent(shape);
        const int width = mi::limit(shape > 75 ? 81920 - 2 * m : 2 * m - 16384, 16384, 32113);
        const int sub = mi::limit((positive(m - 16384) - 9830) * 5, 0, 32767);
        const int blend = mi::limit(4 * m - 32768, 0, 32767);
        // Round the edge to a visible column, even at 98% pulse width.
        const int edge = mi::limit((46 * width + 16384) >> 15, 1, 45);
        int prev = 0;
        for (int x = 0; x < 92; ++x) {
            const int pos = x % 46;
            const int wave = mix(pos * 65535 / 45 - 32768, pos < edge ? -32767 : 32767, blend);
            const int y = 75 - ratioOf((wave + (x < 46 ? sub : -sub)) * 26, 32768 + sub / 2);
            if (x) stroke(c, 375 + x, prev, 376 + x, y, accent[3]);
            prev = y;
        }
    }
}

static void ratioPicture(void *c, int ratio, bool pair = false) {
    // Same time window on both traces. The upper trace always spans one cycle.
    plot<188>(c, 34, pair ? accent[1] : ghost, [](int u) { return 54 - sn(u >> 1, 15); });
    plot<188>(c, 34, accent[1], [&](int u) { return 96 - sn((u * ratio) >> 13, 15); });
}

static void modulationPicture(void *c, int id, int a, int b, int d, unsigned dirty) {
    if (dirty & Harmonics) ratioPicture(c, fm_ratios[a]);
    if (dirty & Timbre) {
        // Show index at a constant ratio so the modulation depth is obvious.
        plot<104>(c, 248, rule, [](int u) { return 75 - sn(u >> 1, 33); });
        plot<104>(c, 248, accent[2], [&](int u) {
            return 75 - sn((u >> 1) + sn(u * 2, b * (100 + b) / 80), 33);
        });
    }
    if (dirty & Morph) {
        if (id == 2) {
            plot<92>(c, 376, accent[3], [&](int u) {
                return 75 - (bend(unsigned(u) << 22, d, skew, 16056) >> 10);
            });
        } else {
            // Below noon feedback changes frequency, above noon it changes phase.
            const int radius = 6 + positive(d - 50) / 2;
            if (d != 50) {
                const int dir = d < 50 ? -1 : 1;
                int x = 422, y = 66 - radius;
                for (int i = 16; i <= 416; i += 16) {
                    int xx = 422 + dir * sn(i, radius), yy = 66 - sn(i + 128, radius);
                    stroke(c, x, y, xx, yy, accent[3], 3);
                    x = xx; y = yy;
                }
                stroke(c, x, y, x - 6 * dir, y + 6, accent[3], 3);
                stroke(c, x, y, x + 7 * dir, y + 4, accent[3], 3);
            } else bar(c, 408, 65, 30, 3, accent[3]);
            center(c, 422, 102, d < 50 ? "FM" : d > 50 ? "PM" : "Off", accent[3], 2);
        }
    }
}

static void sixPicture(void *c, int id, int a, int b, int d, unsigned dirty) {
    if (dirty & Harmonics) {
        const int idx = patch(id - 1, a);
        // Operator targets for the selected patch. Grey caps mark carriers.
        const unsigned char *route = routes + 6 * patches[idx * 2];
        for (int j = 0; j < 6; ++j) {
            const int *op = dx_data[idx] + 14 + j * 14;
            const int x = 68 + 24 * j, y = 80 - op[10] / 390;
            bar(c, x, y, 2, 86 - y, ghost);
            disk(c, x, y, (route[j] & 3) ? accent[1] : ink);
            bar(c, x - 8, 86, 18, 2, rule);
        }
        center(c, 128, 97, patch_names[idx], accent[1], 2);
    }
    if (dirty & Timbre) brightness(c, b);
    if (dirty & Morph) {
        // Speed raises the time scale in the Plaits envelope.
        const int attack = 5 + 27 * d / 100, fall = 9 + d / 2;
        bar(c, 376, 108, 94, 2, rule);
        stroke(c, 376, 108, 376 + attack, 41, accent[3]);
        stroke(c, 376 + attack, 41, 376 + attack + fall, 108, accent[3]);
        disk(c, 376 + attack, 41, accent[3]);
    }
}

static void terrainPicture(void *c, int terrain, int radius, int offset, unsigned dirty) {
    if (dirty & Harmonics) {
        const int z = mi::limit(mul(percent(terrain), 30106), 0, 28672);
        const int bank = mi::limit(z >> 12, 0, 6);
        const int fraction = mi::limit((z - bank * 4096) * 8, 0, 32767);
        // Read three slices from the actual terrain, from back to front.
        for (int j = 0; j < 3; ++j) {
            const short *slice = terrains + 4225 * bank + 65 * (13 + j * 18);
            plot<188>(c, 34, j == 2 ? accent[1] : ghost, [&](int u) {
                int i = u >> 4;
                return 54 + j * 21 - (mix(slice[i], slice[i + 4225], fraction) >> 11);
            }, j == 2 ? 2 : 1);
        }
    }
    if (dirty & Timbre) {
        ellipse(c, 300, 75, 36, 36, rule);
        const int r = 4 + radius * 32 / 100;
        ellipse(c, 300, 75, r, r, accent[2], 2);
        bar(c, 300, 75, r, 2, accent[2]);
        disk(c, 300 + r, 75, accent[2]);
    }
    if (dirty & Morph) {
        bar(c, 376, 74, 93, 2, rule);
        bar(c, 422, 43, 1, 64, rule);
        const int x = 387 + offset * 70 / 100;
        ellipse(c, x, 75, 10, 25, accent[3], 2);
        disk(c, x, 75, accent[3]);
    }
}

static void chordPicture(void *c, int a) {
    static const char *const names[] = {
        "Octave", "5th", "Sus4", "Minor", "Min 7", "Min 9", "Min 11", "6/9", "Maj 9", "Maj 7", "Major"};
    const int ch = Voice::selectStep(a * 1122, 0, 10);
    // Four pitch marks, including octave doublings, in semitone order.
    for (int j = 0; j < 4; ++j) {
        int interval = 0;
        const int ratio = chords[ch * 4 + j];
        while (interval < 17 && ratio > (pitch[48 + interval] + pitch[49 + interval]) / 2)
            ++interval;
        int x = 45 + j * 43, y = 83 - interval * 11 / 4;
        bar(c, x, 88, 37, 2, rule);
        bar(c, x, y - 3, 37, 6, accent[1]);
    }
    center(c, 128, 97, names[ch], accent[1], 2);
}

static void patternPicture(void *c, int b) {
    const int pattern = Voice::selectStep(b * 1200, 0, 11);
    const int mode = pattern / 3, octaves = 1 << (pattern % 3);
    // Use a fixed four-note example so pitch selection stays in the chord area.
    static const int order[] = {0, 5, 2, 7, 3, 6, 1, 4};
    for (int i = 0; i < 8; ++i) {
        const int row = mode == 0 ? i : mode == 1 ? 7 - i : mode == 2 ?
                        7 - positive(2 * i - 7) : order[i];
        bar(c, 248 + 13 * i, 86 - row * (3 + octaves), 11, 5, accent[2]);
    }
    center(c, 300, 98, octaves == 1 ? "1 oct" : octaves == 2 ? "2 oct" : "4 oct", accent[2], 2);
}

static void chordWave(void *c, int d, bool strings) {
    // Show one oscillator, with the five voice crossfade points averaged.
    const int m = percent(d);
    const int reg = strings ? m * 10 : mi::limit(32767 - mul(m, 35225) * 2, 0, 32767) * 7;
    const int scan = mi::limit(mul(m - 17531, 35226) * 2, 0, 32767) * 14;
    const int w = (strings ? 192 : 203) + (reg >> 15);
    int wt = 0;
    static const int fades[] = {18022, 15401, 16056, 16712, 17367};
    if (!strings)
        for (int fade : fades)
            wt += mi::limit(50 * (m - fade), 0, 32767);
    wt /= 5;
    plot<92>(c, 376, accent[3], [&](int u) {
        const unsigned phase = unsigned(u) << 22;
        int y = mix(wave(w, phase), wave(w + 1, phase), reg & 32767);
        if (wt) {
            int lo = chord_waves[scan >> 15], hi = chord_waves[1 + (scan >> 15)];
            y = mix(y, mix(wave(lo, phase), wave(hi, phase), scan & 32767), wt);
        }
        return 75 - (y >> 10);
    });
}

// Draw every edge, including pulses too short to survive a 2-pixel sample.
// A one-pixel vertical avoids filling in the gaps at maximum sync.
template <int width, int periods> static void pulseTrace(void *c, int start, unsigned colour,
                       int ratio, int threshold, int height) {
    const int cycle = width / periods;
    int left = 0, y = 75 + height;
    for (int i = 1; i < width; ++i) {
        // Sample pixel centres so the final 2% of a Chiptune cycle is visible.
        const int phase = ((2 * (i % cycle) + 1) * ratio * 4 / cycle) & 32767;
        int next = phase < threshold ? 75 + height : 75 - height;
        if (next == y) continue;
        bar(c, start + left, y, i - left, 2, colour);
        bar(c, start + i, 75 - height, 1, 2 * height + 2, colour);
        left = i;
        y = next;
    }
    bar(c, start + left, y, width - left, 2, colour);
}

static void chordControls(void *c, int id, int a, int b, int d, unsigned dirty) {
    if (dirty & Harmonics) chordPicture(c, a);
    if (id == 8) {
        if (dirty & Timbre) patternPicture(c, b);
        if (dirty & Morph) pulseTrace<92, 2>(c, 376, accent[3], chip_slave[d], 16384, 27);
        return;
    }
    if (dirty & Timbre) {
        if (id == 7) {
            filterCurve(c, b, false, 75);
            // Chorus opens on either side of noon.
            for (int sign = -1; sign <= 1; sign += 2)
                plot<104>(c, 248, accent[2], [&](int u) {
                    return 96 + sign * sn(u, positive(b - 50) * 12 / 50);
                });
        } else {
            // Each inversion brings the bottom note up an octave.
            const int step = b * 20, low = step / 100;
            for (int j = 0; j < 5; ++j) {
                int amount = j == 0 ? 100 - step % 100 : j == 4 ? step % 100 : 100;
                int x = 250 + ((low + j) & 3) * 26;
                int y = 108 - (low + j) * 3;
                bar(c, x, y - 2, 23 * amount / 100, 6, accent[2]);
            }
            bar(c, 249, 113, 103, 1, rule);
            disk(c, 250 + b, 113, accent[2]);
        }
    }
    if (dirty & Morph) chordWave(c, d, id == 7);
}

static void analogPicture(void *c, int a, int b, int d, unsigned dirty) {
    if (dirty & Harmonics) ratioPicture(c, detune[a]);
    if (dirty & Timbre) {
        const int width = mi::limit(mul(percent(b), 42598) - 4915, 164, 16384);
        const unsigned sync = sync_ratio[mi::limit(2 * b - 100, 0, 100)];
        const int height = mi::limit(b * 8, 0, 100) * 31 / 100;
        pulseTrace<104, 1>(c, 248, accent[2], sync, width, height);
    }
    if (dirty & Morph) {
        const short *row = d < 48 ? variable_saw + 257 * d : saw_ramp;
        const int edge = d < 48 ? 256 : saw_edge[d - 48];
        const int gain = mi::limit((32767 - percent(d)) * 8, 655, 32767);
        plot<92>(c, 376, accent[3], [&](int u) {
            int k = (u & 511) >> 1;
            return 75 - (mul(k < edge ? row[k] : 19114, gain) >> 9);
        });
    }
}

static void shapingPicture(void *c, int a, int b, int d, unsigned dirty) {
    if (dirty & Harmonics) {
        const int shape = 4 * percent(a);
        const short *row = shapes + 257 * (shape >> 15);
        plot<188>(c, 34, accent[1], [&](int u) {
            int i = u >> 2;
            return 75 - (mix(row[i], row[i + 257], shape & 32767) >> 10);
        });
    }
    if (dirty & Timbre) {
        plot<104>(c, 248, accent[2], [&](int u) {
            const int index = 256 + ((u - 512) * (16 + b * 235 / 100) / 512);
            return 75 - (lut_fold[index] >> 10);
        });
    }
    if (dirty & Morph) {
        const int tip = 422 + d * 41 / 100;
        bar(c, 422, 42, 1, 66, rule);
        stroke(c, 376, 106, tip, 43, accent[3]);
        stroke(c, tip, 43, 468, 106, accent[3]);
        disk(c, tip, 43, accent[3]);
    }
}

static void spectralPicture(void *c, int id, int a, int b, int d, unsigned dirty) {
    if (id == 12) {
        if (dirty & Harmonics) ratioPicture(c, split[a], true);
        if (dirty & Timbre) {
            // Sweep a fixed pair of formants, separate from the ratio control.
            const int pos = 10 + b * 59 / 100;
            for (int j = 0; j < 21; ++j) {
                int dx = j * 5 - pos;
                int h = ratioOf(60 * 40, 40 + dx * dx) + ratioOf(43 * 45, 45 + (dx - 22) * (dx - 22));
                bar(c, 248 + 5 * j, 109 - h, 4, h + 1, accent[2]);
            }
        }
        if (dirty & Morph) {
            const short *row = grain_window + grain_start[d];
            bar(c, 376, 108, 94, 2, rule);
            plot<92>(c, 376, accent[3], [&](int u) {
                const int k = mi::limit(u >> 2, 0, grain_end[d] + 1);
                return 108 - row[k] * 65 / 32768;
            });
        }
    } else {
        if (dirty & Harmonics) {
            // Separate the number of peaks, centre frequency and roll-off.
            const int n = 256 + a * a * 7 / 20;
            for (int j = 0; j < 31; ++j) {
                int h = 36 + sn((j - 15) * n / 30 + 128, 30);
                bar(c, 34 + j * 6, 108 - h, 4, h, accent[1]);
            }
        }
        if (dirty & Timbre) {
            for (int j = 0; j < 15; ++j) {
                const int x = 249 + j * 7, delta = x - 251 - b * 96 / 100;
                int h = 4 + ratioOf(56 * 180, 180 + delta * delta);
                bar(c, x, 108 - h, 5, h, ghost);
            }
            const int x = 251 + b * 96 / 100;
            bar(c, x, 43, 2, 66, accent[2]);
            disk(c, x, 43, accent[2]);
        }
        if (dirty & Morph) {
            int reach = 43 - d * 36 / 100;
            stroke(c, 377, 107, 467, 107, rule);
            stroke(c, 422 - reach, 107, 422, 42, accent[3]);
            stroke(c, 422, 42, 422 + reach, 107, accent[3]);
        }
    }
}

static void bankPicture(void *c, int a, int b, int d, unsigned dirty) {
    if (dirty & Harmonics) {
        // Banks run 1, 2, 3, 4, 4, 3, 2, 1. The second half favours stepped scans.
        const int z = percent(a) * 7;
        const int bank = z >> 15, amount = mi::limit(z - 3 * 32768, 0, 32767);
        const int mixZ = Voice::quantize(z, amount);
        const int lo = Voice::waveId(3, 3, bank), hi = Voice::waveId(3, 3, bank + 1);
        plot<188>(c, 34, accent[1], [&](int u) {
            const unsigned p = unsigned(u) << 22;
            return 67 - (mix(wave(lo, p), wave(hi, p), mixZ) * 26 >> 15);
        });
        for (int j = 0; j < 8; ++j) {
            int x = 37 + j * 23;
            bar(c, x, 101, 20, 7, rule);
            const int weight = j == bank ? 32767 - mixZ : j == bank + 1 ? mixZ : 0;
            bar(c, x, 101, 20, (weight * 7 + 16384) >> 15, accent[1]);
        }
        disk(c, 47 + a * 161 / 100, 105, accent[1]);
    }
    for (int j = 0; j < 8; ++j) {
        if (dirty & Timbre) bar(c, 252, 40 + 9 * j, 95, 4, rule);
        if (dirty & Morph) bar(c, 385 + 10 * j, 40, 5, 68, rule);
    }
    if (dirty & Timbre) bar(c, 252, 39 + b * 63 / 100, 95, 6, accent[2]);
    if (dirty & Morph) bar(c, 384 + d * 70 / 100, 40, 7, 68, accent[3]);
}

static void speechPicture(void *c, int a, int b, int d, unsigned dirty) {
    if (dirty & Harmonics) {
        // First the formant, SAM and LPC voices, then five recorded word banks.
        const int h = percent(a);
        const int bank = Voice::speechBank(h);
        const int voice = bank >= 0 ? 3 + bank : h * 6 < 16384 ? 0 : h * 6 < 49152 ? 1 : 2;
        static const char *const labels[] = {
            "Formant", "SAM", "LPC", "Words 1", "Words 2", "Words 3", "Words 4", "Words 5"};
        center(c, 128, 48, labels[voice], accent[1], 3);
        for (int j = 0; j < 8; ++j)
            bar(c, 37 + 23 * j, 86, 18, 9, j == voice ? accent[1] : rule);
        disk(c, 38 + 178 * a / 100, 104, accent[1]);
    }
    if (dirty & Timbre) {
        // The register shifts the formants. Draw the mouth independently of voice.
        for (int j = 0; j < 3; ++j) {
            int x = 250 + b * 41 / 100 + 20 * j;
            int h = 64 - 17 * j;
            bar(c, x, 108 - h, 13, h, accent[2]);
        }
        bar(c, 248, 108, 105, 2, rule);
    }
    if (dirty & Morph) {
        const int width = 18 + d / 4, height = 5 + (50 - positive(50 - d)) / 2;
        ellipse(c, 422, 74, width, height, accent[3], 3);
        bar(c, 380, 113, 85, 1, rule);
        disk(c, 380 + d * 84 / 100, 113, accent[3]);
    }
}

static void cloudPicture(void *c, bool particlesMode, int spread, int density, int tail, unsigned dirty) {
    if (dirty & Harmonics) {
        // Fixed event positions make a widening pitch range easy to distinguish
        // from a change in event rate.
        static const int heights[] = {0, 5, -4, 3, -7, 1, 6, -2, 8, -5, 2, -8};
        const int range = 2 + 31 * spread / 100;
        bar(c, 34, 74, 189, 1, rule);
        for (int j = 0; j < 12; ++j) {
            int x = 43 + j * 15, y = 74 - heights[j] * range / 8;
            if (particlesMode) disk(c, x, y, accent[1]);
            else bar(c, x - 6, y - 2, 13, 5, accent[1]);
        }
    }
    if (dirty & Timbre) {
        unsigned seed = 75;
        const int count = 3 + density * 45 / 100;
        for (int j = 0; j < count; ++j) {
            int x = 251 + (j * 43) % 97;
            int y = 75 + noiseArt(seed, 32);
            if (particlesMode) disk(c, x, y, accent[2]);
            else bar(c, x - 4, y - 1, 10, 3, accent[2]);
        }
    }
    if (dirty & Morph) {
        if (!particlesMode) {
            const int width = 8 + 83 * tail / 100;
            for (int j = 0; j < 3; ++j) {
                bar(c, 376, 48 + j * 25, 93, 2, rule);
                bar(c, 376, 45 + j * 25, width, 8, accent[3]);
            }
        } else if (tail <= 50) {
            bar(c, 378, 107, 92, 2, rule);
            // More reverb to the left of centre. Centre leaves a dry impulse.
            for (int i = 0; i < 8; ++i) {
                int h = i == 0 ? 67 : 3 + (50 - tail) * (9 - i) / 8;
                bar(c, 379 + i * 12, 108 - h, 5, h, accent[3]);
            }
        } else {
            int w = 56 - tail / 2;
            plot<92>(c, 376, accent[3], [&](int u) {
                const int dx = (u - 512) * 46 / 512;
                return 108 - ratioOf((tail - 34) * w * w, w * w + dx * dx);
            });
        }
    }
}

static void resonatorPicture(void *c, bool modal, int a, int b, int d, unsigned dirty) {
    if (dirty & Harmonics) {
        if (modal) {
            // Structure determines spacing. Hold the heights constant here.
            for (int j = 0; j < 9; ++j) {
                int x = 37 + j * 11 + a * j * j / 72;
                bar(c, x, 46 + j * 4, 5, 62 - j * 4, accent[1]);
            }
        } else {
            // Keep the ends pinned. More dispersion bends the overtones of the string.
            bar(c, 33, 44, 3, 62, ghost);
            bar(c, 221, 44, 3, 62, ghost);
            plot<184>(c, 36, ghost, [](int u) { return 75 + sn(u / 4, 25); });
            plot<184>(c, 36, accent[1], [&](int u) {
                const int bend = sn(u / 4, 11 + a / 4);
                return 75 - sn(u * (100 + a * 4) / 400, bend);
            });
        }
    }
    if (dirty & Timbre) brightness(c, b);
    if (dirty & Morph) {
        bar(c, 376, 75, 94, 1, rule);
        // One visible strike, then lose a fraction of the amplitude at
        // each column. At Damp 0 the wave keeps its full height.
        const int damp = 100 - d;
        const int loss = damp * 8 + ((damp * damp * damp) >> 6);
        int amplitude = 37 << 10;
        plot<92>(c, 376, accent[3], [&](int u) {
            if (!u) return 75;
            const int height = (amplitude + 512) >> 10;
            amplitude -= (amplitude * loss) >> 15;
            return 75 - sn(2 * u + 64, height);
        });
    }
}

static void picture(void *c, const int *v, unsigned dirty) {
    const int id = v[0], a = v[1], b = v[2], d = v[3];
    switch (id) {
    case 1: filterPicture(c, a, b, d, dirty); break;
    case 2: case 11: modulationPicture(c, id, a, b, d, dirty); break;
    case 3: case 4: case 5: sixPicture(c, id, a, b, d, dirty); break;
    case 6: terrainPicture(c, a, b, d, dirty); break;
    case 7: case 8: case 15: chordControls(c, id, a, b, d, dirty); break;
    case 9: analogPicture(c, a, b, d, dirty); break;
    case 10: shapingPicture(c, a, b, d, dirty); break;
    case 12: case 13: spectralPicture(c, id, a, b, d, dirty); break;
    case 14: bankPicture(c, a, b, d, dirty); break;
    case 16: speechPicture(c, a, b, d, dirty); break;
    case 17: case 19: cloudPicture(c, id == 19, a, b, d, dirty); break;
    case 18: filteredNoisePicture(c, a, b, d, dirty); break;
    case 20: case 21: resonatorPicture(c, id == 21, a, b, d, dirty); break;
    case 22: case 23: case 24:
        if (id == 22) kickPicture(c, a, b, dirty);
        else if (id == 23) snarePicture(c, a, b, dirty);
        else hatPicture(c, a, b, dirty);
        if (dirty & Morph) drumDecayPicture(c, d);
        break;
    }
}
// The longest numbered title starts at x=123. Keep the same signature on
// both views, outside the area cleared for model and Shift changes.
static void engineMark(void *c) {
    op1f_paint_block(c, 8, 6, 38, 20, signature::mark, 38, -1);
}
static void shiftMark(void *c) {
    bar(c, 391, 10, 2, 13, accent[1]);
    op1f_paint_line(c, 386, 15, 391, 10, 2, accent[1]);
    op1f_paint_line(c, 392, 10, 397, 15, 2, accent[1]);
    op1f_paint_text(c, 406, 9, "SHIFT", accent[1], 2);
}
// The selector and the header use the same 1-based model number. Reserve
// a six-pixel gap so even "20 Inharmonic string" fits beside the status.
static void modelTitle(void *c, int id, bool hot = false) {
    const char *title = titles[id - 1];
    const char digits[] = {char('0' + id / 10), char('0' + id % 10), 0};
    int x = 240 - 15;
    for (const char *ch = title; *ch; ++ch) x -= 6;
    op1f_paint_text(c, x, 9, digits, hot ? accent[0] : grey, 2);
    op1f_paint_text(c, x + 30, 9, title, hot ? accent[0] : ink, 2);
}
static void heading(void *c, int id, bool shift, unsigned hint, const char *status) {
    if (shift) shiftMark(c);
    modelTitle(c, id, hint == 1);
    if (!shift) {
        // Match the three banks and eight LED positions in Plaits Ui::BankToColor.
        static constexpr unsigned leds[] = {
            OP1F_COLOUR(255, 220, 48), OP1F_COLOUR(64, 232, 112), OP1F_COLOUR(255, 60, 56)};
        const int bank = (id - 1) / 8;
        const int row = (id - 1) % 8;
        for (int i = 0; i < 3; ++i)
            bar(c, 417 + 17 * i, 14, 13, 4, i == bank ? leds[bank] : rule);
        for (int j = 0; j < 8; ++j)
            bar(c, 9, 32 + j * 12, 6, 6, j == row ? leds[bank] : rule);
    }
    if (status) op1f_paint_text(c, 365, 12, status, grey, 1);
}
static void knobValue(void *c, int val, int ix, int k, bool active) {
    const int x = 60 + 120 * k;
    char value[9];
    number(value, val - (ix == 6 ? 24 : 0));
    if (!ix && val < 10) {
        value[1] = value[0];
        value[0] = '0';
        value[2] = 0;
    }
    if (active) bar(c, x - 38, 135, 76, 33, accent[k]);
    center(c, x, 141, value, active ? 0 : ink, 3);
}
static void knobName(void *c, const int *v, bool shift, int ix, int k, bool active) {
    const int id = v[0], x = 60 + 120 * k;
    const char *name = sceneLabel(id, k, shift, v[1]);
    if (active && id == 19 && ix == 3)
        name = v[3] < 50 ? "Space" : v[3] == 50 ? "Dry" : "Q";
    if (active && id == 22 && ix == 1) name = v[1] > 50 ? "Drive" : "Hit";
    center(c, x, 179, name, accent[k], 2);
}
// The base alternates two pictures. Track only the values in each one.
// A timeout clears the highlight without erasing the value or its diagram.
static void scene(void *c, const int *v, bool shift, const Op1fFrame *frame) {
    SceneState &old = scenes[op1f_frame_picture(frame) & 1];
    const bool held = op1f_frame_held(frame);
    const bool prior = held && old.values[0] != 0;
    const bool layer = !prior || shift != old.shifted;
    const bool model = !prior || old.values[0] != v[0];
    const unsigned hint = turnFocus(frame->ms, shift);
    const char *status = shift ? nullptr : twine_meter::status(v[0]);
    op1f_page_hold(&CARD, 0);
    if (!model && !layer && hint == old.hint && status == old.status) {
        const int offset = shift ? 4 : 0;
        const auto *last = old.values + offset;
        const int *current = v + offset;
        if (current[0] == last[0] && current[1] == last[1] &&
            current[2] == last[2] && current[3] == last[3]) return;
    }
    if (held && !prior) bar(c, 0, 0, 480, 212, 0);
    if (!prior) engineMark(c);
    if (prior && (layer || (model && !shift))) {
        // Clean only the old plots. The meter tracks cover their own pixels.
        if (old.shifted) {
            bar(c, 16, 34, 88, 79, 0);
            bar(c, 126, 51, 108, 46, 0);
            bar(c, 251, 50, 100, 49, 0);
            bar(c, 377, 42, 88, 65, 0);
            bar(c, 299, 202, 2, 10, 0);
        } else {
            bar(c, 0, 28, 480, 97, 0);
        }
    }
    if (layer || model || status != old.status || (hint == 1) != (old.hint == 1)) {
        if (prior && model) bar(c, 123, 9, 234, 14, 0);
        if (prior && layer) bar(c, 364, 7, 104, 18, 0);
        else if (prior && status != old.status) bar(c, 365, 12, 42, 8, 0);
        heading(c, v[0], shift, hint, status);
    }
    // A new model can reinterpret unchanged knob positions. Speech's
    // orange selector also changes range with the ochre bank.
    const bool bankChange = !shift && v[0] == 16 &&
        Voice::speechBank(percent(v[1])) != Voice::speechBank(percent(old.values[1]));
    const unsigned newScale = !shift && model
        ? selectorColumns(old.values[0]) | selectorColumns(v[0]) : 0;
    unsigned dirty = 0;
    for (int k = 0; k < 4; ++k) {
        const int ix = k + (shift ? 4 : 0);
        const bool changed = layer || v[ix] != old.values[ix] ||
                             (newScale & (1u << k)) || (bankChange && k == 3);
        const bool active = hint == unsigned(ix + 1);
        const bool wasActive = old.hint == unsigned(k + 1 + (old.shifted ? 4 : 0));
        if (shift && changed) {
            if (!layer && (k == 1 || k == 2)) bar(c, 120 * k, 50, 120, 49, 0);
            outputPicture(c, k, v[ix]);
        } else if (!shift && k && (changed || model)) {
            dirty |= 1u << k;
            if (!model && !layer) {
                static const int edges[] = {0, 18, 235, 365, 480};
                bar(c, edges[k], 28, edges[k+1] - edges[k], 97, 0);
            }
        }
        const Choice reading = !shift && k && (changed || active != wasActive)
                                   ? choice(v[0], k, v[ix], v[1]) : Choice{v[ix], 0};
        if (changed) {
            level(c, k, reading.position(), shift);
            old.values[ix] = v[ix];
        }
        const bool value = changed || active != wasActive;
        if (value) {
            if (prior && !active) {
                if (wasActive) bar(c, 22 + 120 * k, 135, 76, 33, 0);
                else bar(c, 33 + 120 * k, 141, 54, 21, 0);
            }
            knobValue(c, reading.number, ix, k, active);
        }
        // Keep fixed labels in place until the model or layer changes.
        if (layer || (!shift && model && k) || (bankChange && (k == 1 || k == 3)) ||
            (value && ((v[0] == 19 && ix == 3) || (v[0] == 22 && ix == 1)))) {
            if (prior) bar(c, 120 * k, 179, 120, 14, 0);
            knobName(c, v, shift, ix, k, active);
        }
    }
    if (dirty) picture(c, v, dirty);
    old.values[0] = v[0];
    old.status = status;
    old.hint = hint;
    old.shifted = shift;
}
} // namespace twine24
