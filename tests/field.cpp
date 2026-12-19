// 64-bit desktop stand-ins for the subset of the Open Field interface we call.
// The actual pack always builds with the upstream 32-bit header and layout checks.
#include <cassert>
#include <cmath>
#include <cstring>
#include <algorithm>
#include <cstdio>
#include <cstdarg>
#include <string>
#include <vector>
#define OP1F_NAMED(x)
#define OP1F_COLOUR(r, g, b) ((((r) & 248) << 8) | (((g) & 252) << 3) | ((b) >> 3))
enum {
    OP1F_SHOWN_UP = 1,
    OP1F_SHOWN_OFF = 2,
    OP1F_VOICE_BEGINS = 1,
    OP1F_VOICE_ENDS = 2,
    OP1F_VOICE_FRESH = 4
};
enum { OP1F_TURN = 4 };
struct Op1fInput { unsigned bytes, what, key; int turn; unsigned mode, screen, shift, mine; };
struct Op1fCard {};
static int displayOption;
static int op1f_option(const Op1fCard *, unsigned i) { assert(i == 0); return displayOption; }
static int registrations;
struct Op1fFrame {
    unsigned bytes;
    const Op1fCard *page;
    void *canvas;
    unsigned shift, ms;
    unsigned reserved[2]{}; // Keep the base frame distinct from the held extension.
};
static_assert(sizeof(Op1fFrame) == 40);
struct Op1fFrameHeld { Op1fFrame frame; unsigned held, picture; };
static unsigned op1f_frame_held(const Op1fFrame *f) {
    return f->bytes >= sizeof(Op1fFrameHeld) ? ((const Op1fFrameHeld*)f)->held : 0;
}
static unsigned op1f_frame_picture(const Op1fFrame *f) {
    return f->bytes >= sizeof(Op1fFrameHeld) ? ((const Op1fFrameHeld*)f)->picture : 0;
}
static unsigned holds;
int op1f_page_hold(const Op1fCard*, unsigned) { ++holds; return 1; }
struct Op1fBlock {};
static bool stageOn = true;
static std::vector<std::string> reports;
int op1f_stage(const Op1fCard *, unsigned index) {
    assert(index == 1);
    return stageOn;
}
__attribute__((format(printf,4,5)))
void op1f_log(int level, const char *file, int line, const char *format, ...) {
    assert(level == 3 && strstr(file,"twine24.cpp") && line == 18);
    char log[220];
    va_list args;
    va_start(args, format);
    int length = vsnprintf(log, sizeof(log), format, args);
    va_end(args);
    assert(length > 0 && length < (int)sizeof(log));
    reports.emplace_back(log);
}
struct Op1fVoiceBlock {
    unsigned bytes, slot, voice, frames, rate;
    int *out;
    const int *values;
    unsigned step;
    int velocity;
    unsigned events, period, playing;
    void *state;
};
static int values[] = {1, 40, 50, 50, 0, 0, 24, 75};
static const char *expected;
static bool found, offPage, badge;
static const char *dialLabels[4];
static char dialValues[4][8];
int op1f_param_heard(const Op1fCard *, unsigned, unsigned, unsigned index, int *out) {
    assert(index < 8);
    *out = values[index];
    return 0;
}
int op1f_page_stand_in(const Op1fCard *, unsigned, void *) { return 1; }
#ifndef PREVIEW
void op1f_paint_block(void *, int x, int y, int w, int h, const unsigned short *pixels, int stride, int key) {
    assert(!offPage && pixels && stride == w && key == -1);
    assert(x >= 0 && y >= 0 && x + w <= 480 && y + h <= 224);
}
void op1f_paint_line(void *, int x, int y, int xx, int yy, int w, unsigned) {
    assert(w >= 1 && w <= 16);
    assert(std::min(x, xx) >= w / 2 && std::max(x, xx) + w / 2 < 480);
    assert(std::min(y, yy) >= w / 2 && std::max(y, yy) + w / 2 < 224);
}
void op1f_paint_box(void *, int x, int y, int w, int h, unsigned) {
    assert(x >= 0 && y >= 0 && x + w <= 480 && y + h <= 224);
}
int op1f_paint_text(void *, int x, int y, const char *str, unsigned, int size) {
    if (offPage)
        assert(y >= 75);
    if (!std::strcmp(str, "SHIFT"))
        badge = true;
    if ((y == 110 || y == 132) && size == 2)
        dialLabels[x / 120] = str;
    if (y == 67 && size == 2) {
        assert(strlen(str) < sizeof(dialValues[0]));
        strcpy(dialValues[x / 120], str);
    }
    if (!std::strcmp(str, expected))
        found = true;
    op1f_paint_box(nullptr, x, y, 6 * size * int(std::strlen(str)), 8 * size, 0);
    return 0;
}
#endif
#include "../build/host/card.inc"
extern "C" const Op1fCard CARD = {};
// The SDK declares this optional function weak before the host provides it.
extern "C" int op1f_extra_engine_twice(const Op1fCard *c, const char *name) {
    assert(c && !strcmp(name, "twine24"));
    return ++registrations > 1;
}
#ifndef PREVIEW
#include "diagnostics.inc"
#include "slots.inc"
#include "../build/host/presets.inc"
static void testPresets() {
    // Field gives us a phase increment at 88.2 kHz. Twine24's internal
    // 44.1 kHz step must be twice that for the same pitch at Tune 0.
    for (int note : {24, 60, 69}) { // C1, middle C and A4
        unsigned step = unsigned(std::round(440. * std::exp2((note - 69.) / 12) * 4294967296. / 88200));
        for (int i = 0; i < 24; ++i) {
            Slot slot{};
            int out[256];
            Op1fVoiceBlock b = {52, 0, 0, 128, 88200, out, presets[i], step, 0x7f000000,
                                OP1F_VOICE_BEGINS | OP1F_VOICE_FRESH, 0, 0, &slot};
            bool audible = false;
            for (int block = 0; block < 512; ++block) {
                render(&b);
                meter_end(nullptr);
                b.events = 0;
                assert(slot.voice.id == i && slot.voice.f == 2 * step);
                for (int j = 0; j < 256; j += 2) {
                    assert(out[j] == out[j + 1]);
                    audible |= out[j] > (1 << 20) || out[j] < -(1 << 20);
                }
            }
            assert(audible);
        }
    }
    clearMeters();
    puts("All 24 presets rendered at C1, C4 and A4 with no transposition");
}
int main() {
    testPresets();
    assert(knobs[7].start == 95 && knobs[7].top == 100);
    testDiagnostics();
    testIndependentSlots();
    int out[256];
    Slot slot{};
    Op1fVoiceBlock b = {52, 0, 0, 128, 88200, out, values, 21426141, 0x7f000000, 4, 0, 0, &slot};
    auto mute = [&] {
        std::fill(out, out + 256, 22);
        render(&b);
        for (int v : out)
            assert(!v);
    };
    mute();
    b.events = 0;
    mute();
    b.events = 1;
    render(&b);
    assert(slot.awake);
    visible(0, OP1F_SHOWN_UP);
    Op1fFrame frame = {40, &CARD, out, 0, 0};
    meter_end(nullptr);
    for (int j = 1; j <= 24; j++) {
        values[0] = j;
        expected = twine24::titles[j - 1];
        found = false;
        draw(&frame);
        assert(found);
        if (j == 20 || j == 21) {
            const int prior = values[3];
            for (int raw : {0, 29, 50, 71, 100}) {
                values[3] = raw;
                draw(&frame);
                assert(std::to_string(100 - raw) == dialValues[3]);
                assert(values[3] == raw);
            }
            values[3] = prior;
        }
        // A press alone swaps all four labels and values. No input event
        // or encoder turn is needed. Releasing immediately restores T1.
        for (int t : {0, 24, 48}) {
            values[6] = t;
            frame.shift = 2;
            badge = false;
            draw(&frame);
            assert(badge);
            const char *names[] = {"AUX mix", "Width", "Tune", "Level"};
            const char *nums[] = {"0", "0", t == 0 ? "-24" : t == 24 ? "0" : "24", "75"};
            for (int i = 0; i < 4; ++i) {
                assert(!strcmp(dialLabels[i], names[i]));
                assert(!strcmp(dialValues[i], nums[i]));
            }
            frame.shift = 0;
            badge = false;
            draw(&frame);
            assert(!badge && !strcmp(dialLabels[0], "Model"));
            for (int i = 1; i < 4; ++i)
                assert(!strcmp(dialLabels[i], twine24::macros[(j - 1) * 3 + i - 1]));
        }
        values[6] = 24;
        int l = out[254], r = out[255];
        b.events = 0;
        render(&b);
        meter_end(nullptr);
        assert(slot.voice.id == j - 1);
        if (j > 1)
            assert(out[0] == l && out[1] == r);
        for (int i = 0; i < 256; i += 2)
            assert(out[i] == out[i + 1]);
        b.events = OP1F_VOICE_ENDS;
        render(&b);
        meter_end(nullptr);
        assert(!slot.voice.gate);
        b.events = OP1F_VOICE_BEGINS;
        render(&b);
        meter_end(nullptr);
        assert(slot.voice.gate);
    }
    // The Field can keep a released voice alive across a model switch.
    // None of the seven FM envelopes may see that as a new press.
    for (int next : {3, 4, 5}) {
        values[0] = 9;
        b.events = OP1F_VOICE_BEGINS | OP1F_VOICE_ENDS;
        render(&b);
        meter_end(nullptr);
        assert(!slot.voice.gate && slot.awake == 2);
        values[0] = next;
        b.events = 0;
        render(&b);
        meter_end(nullptr);
        assert(!slot.voice.gate && slot.awake == 2);
        for (int j = 0; j < 7; ++j)
            assert(slot.voice.s.v[j] == 3);
        b.events = OP1F_VOICE_BEGINS;
        render(&b);
        meter_end(nullptr);
        assert(slot.voice.gate && slot.awake == 1);
        assert(slot.voice.s.v[0] != 3);
    }
    puts("Switching released voices to all three FM banks keeps the gate closed until retrigger.");
    // The two peaks are independent of the selected model and survive
    // the engine being disabled. No text may overlap the base's notice.
    auto recordPeak = [](int id, unsigned begin, unsigned end) {
        values[0] = id;
        twine_meter::record(values, 0, twine_meter::Attack, begin, end);
        meter_end(nullptr);
    };
    recordPeak(19, 0xfffffff0u, 86384u);
    recordPeak(19, 0, 75);
    recordPeak(23, 10, 68112);
    recordPeak(18, 0, 120000);
    assert(twine_meter::peak(19) == 86400 && twine_meter::peak(23) == 68102);
    char digits[8];
    twine24::peakText(digits, 0);
    assert(!strcmp(digits, "-"));
    twine24::peakText(digits, 100000);
    assert(!strcmp(digits, "100000"));
    twine24::peakText(digits, 0xffffffffu);
    assert(!strcmp(digits, ">1M"));
    values[0] = 19;
    expected = "86400";
    found = false;
    draw(&frame);
    assert(found);
    visible(0, OP1F_SHOWN_UP | OP1F_SHOWN_OFF);
    values[0] = 18;
    frame.shift = 1;
    badge = false;
    offPage = true;
    expected = "68102";
    found = false;
    draw(&frame);
    assert(found);
    expected = "86400";
    found = false;
    draw(&frame);
    assert(found);
    assert(!badge);
    frame.shift = 0;
    offPage = false;
    visible(0, OP1F_SHOWN_UP);
    for (int j = 3; j <= 5; j++) {
        values[0] = j;
        for (int h = 0; h <= 100; h++) {
            values[1] = h;
            expected = twine24::patch_names[twine24::patch(j - 1, h)];
            found = false;
            draw(&frame);
            assert(found);
        }
    }
    // Give every allocated voice a different pitch and interleave six
    // simultaneous streams. An isolated copy must render identically.
    static Slot voices[6], reference;
    static int outputs[6][256], isolated[256];
    static_assert(sizeof(Slot) <= 17984, "voice fits the request");
    for (int model : {7, 18, 19, 20, 21, 23}) {
        values[0] = model;
        values[1] = 83;
        values[2] = 100;
        values[3] = 9;
        values[5] = 100;
        for (int block = 0; block < 512; ++block) {
            b.events = !block ? 5 : (block % 157 == 0 ? 1 : 0);
            for (int j = 0; j < 6; ++j) {
                b.step = 3185015u * (j + 1);
                b.voice = j;
                b.state = voices + j;
                b.out = outputs[j];
                render(&b);
            }
            b.state = &reference;
            b.out = isolated;
            render(&b);
            assert(!std::memcmp(isolated, outputs[5], sizeof(isolated)));
        }
    }
    b.out = out;
    b.state = &slot;
    b.voice = 0;
    b.step = 21426141;
    values[1] = 40;
    values[2] = 50;
    values[3] = 50;
    values[0] = 11;
    values[5] = 100;
    b.events = 5;
    render(&b);
    int diff = 0;
    for (int i = 0; i < 256; i += 2)
        diff += out[i] != out[i + 1];
    assert(diff > 100);
    values[7] = 0;
    render(&b);
    for (int v : out)
        assert(!v);
    values[7] = 75;
    b.rate = 44100;
    mute();
    b.rate = 88200;
    b.events = 4;
    mute();
    b.state = nullptr;
    mute();
    puts("Six interleaved voices, state isolation and retriggers passed");
    puts("Field stand-ins: display bounds, parameter readout, voice events, switching and stereo "
         "passed");
}

#endif
