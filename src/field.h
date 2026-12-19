#pragma once
// One translation unit per card. The public base owns the patch, voice
// allocator, ADSR, post-voice gain, LFOs and selected effect instance.
#define STR0(x) #x
#define STR(x) STR0(x)
extern "C" const Op1fCard CARD OP1F_NAMED(STR(CARD));
static volatile unsigned place, shown;
#if MULTI
// A passive hint only. Let the base keep every event, including Shift.
// Using the physical turn avoids a permanent popup when an LFO moves a value.
static volatile unsigned lastTurn;
extern "C" int turn_hint(const Op1fInput *e) OP1F_NAMED("turn_hint");
extern "C" int turn_hint(const Op1fInput *e) {
    if (e->bytes >= 36 && e->mine && e->what == OP1F_TURN && e->key < 4 && e->turn)
        lastTurn = ((lastTurn + 8u) & ~7u) | (e->shift ? 4u : 0u) | e->key;
    return 0;
}
#endif
extern "C" void visible(unsigned where, unsigned how) OP1F_NAMED("visible");
extern "C" void visible(unsigned where, unsigned how) {
    place = where;
    shown = how;
}

#ifdef KIND_ENGINE
#if MULTI
#include "diagnostics.h"
// The base allocates one Slot for each (sound, voice). Register only
// from the display thread. A missing capability keeps single-slot use.
extern "C" int op1f_extra_engine_twice(const Op1fCard *, const char *)
    OP1F_NAMED("op1f_extra_engine_twice") __attribute__((weak));
#ifdef __bfin__
static inline unsigned renderStamp() {
    unsigned stamp;
    asm volatile("%0 = CYCLES;" : "=d"(stamp) : : "memory");
    return stamp;
}
#endif
#endif
struct Slot {
    unsigned awake;
    DSP::Voice voice;
};
static_assert(sizeof(Slot) <= (MULTI ? 17984 : 256), "voice request");
extern "C" void render(const Op1fVoiceBlock *b) OP1F_NAMED("render");
extern "C" void render(const Op1fVoiceBlock *b) {
    Slot *slot = b->bytes >= 52 ? (Slot *)b->state : nullptr;
    bool start = slot && (b->events & OP1F_VOICE_BEGINS) != 0;
    if (slot && (b->events & OP1F_VOICE_FRESH))
        slot->awake = 0;
    if (!slot || (!slot->awake && !start) || b->frames != 128 || b->rate != 88200) {
        for (unsigned i = 0; i < b->frames * (MULTI ? 2 : 1); ++i)
            b->out[i] = 0;
        return;
    }
#if MULTI
#ifdef __bfin__
    const unsigned before = renderStamp();
#endif
    slot->voice.block(b->out, b->step, b->values, start, !slot->awake,
                      (b->events & OP1F_VOICE_ENDS) != 0, b->velocity >> 24);
#ifdef __bfin__
    const unsigned after = renderStamp();
#else
    const unsigned before = 0, after = 1;
#endif
    // Keep release state across blocks, including model changes during a
    // tail. A new note takes priority for the cost of the strike itself.
    bool release = (b->events & OP1F_VOICE_ENDS) || (!start && slot->awake == 2);
    twine_meter::record(b->values, b->voice,
                    start ? twine_meter::Attack : (release ? twine_meter::Release : twine_meter::Held),
                    before, after, b->slot);
    slot->awake = release ? 2 : 1;
#else
    slot->awake = 1;
    slot->voice.block(b->out, b->step, b->values, start);
#endif
}
#elif defined(KIND_EFFECT)
// Effects have four normal knobs. Queue Shift-turns for the frame thread,
// the only place allowed to change an extended parameter.
static volatile int turns[4];
static volatile unsigned owner;
extern "C" int knob(const Op1fInput *e) OP1F_NAMED("knob");
extern "C" int knob(const Op1fInput *e) {
    if (e->bytes < 36 || !e->mine || !e->shift || e->what != OP1F_TURN || e->key >= 4)
        return 0;
    unsigned where = place;
    if (where > OP1F_PLACE_MASTER)
        return 0;
    if (where != owner) {
        for (int i = 0; i < 4; ++i)
            turns[i] = 0;
        owner = where;
    }
    turns[e->key] = mi::limit(turns[e->key] + (e->turn >> 10), -100, 100);
    return 1;
}
extern "C" void process(const Op1fEffectBlock *b) OP1F_NAMED("process");
extern "C" void process(const Op1fEffectBlock *b) {
    if (b->bytes < 44 || !b->state || b->frames != 64)
        return;
    unsigned count;
    const int *more = op1f_more_of_effect(b, &count);
    ((DSP::State *)b->state)
        ->block(b->left, b->right, b->values, b->fresh != 0, count == 4 ? more : nullptr);
}
#else
static volatile int controls[4] = {knobs[0].start, knobs[1].start, knobs[2].start, knobs[3].start};
static volatile unsigned held, epoch;
static dice::Player player;
extern "C" int knob(const Op1fInput *e) OP1F_NAMED("knob");
extern "C" int knob(const Op1fInput *e) {
    if (e->bytes < 36 || !e->mine || e->what != OP1F_TURN || e->key >= 4)
        return 0;
    int i = e->key;
    controls[i] = mi::limit(controls[i] + (e->turn >> 10), i == 1 ? 1 : 0, knobs[i].top);
    return 1;
}
extern "C" void run_event(unsigned host, unsigned how) OP1F_NAMED("run_event");
extern "C" void run_event(unsigned host, unsigned how) {
    if (host)
        return;
    // On stop the base releases any note still on its list.
    held = 0;
    ++epoch;
    (void)how;
}
extern "C" int key_event(const Op1fKey *e) OP1F_NAMED("key_event");
extern "C" int key_event(const Op1fKey *e) {
    if (e->bytes < 32 || e->host || e->key < -53 || e->key > 74 || e->note > 127)
        return 0;
    unsigned id = (unsigned(e->key + 53) + 1u) + (e->from == OP1F_FROM_MIDI ? 256u : 0u);
    if (e->what == OP1F_DOWN)
        held = (id << 16) | (e->velocity << 8) | e->note;
    else if (e->what == OP1F_UP) {
        unsigned was = op1f_mask();
        if ((held >> 16) == id)
            held = 0;
        op1f_unmask(was);
    } else
        return 0;
    return 1;
}
struct Output {
    bool on(unsigned n, unsigned v) { return op1f_note_on(&CARD, n, v, OP1F_NOTE_NO_MIDI) != 0; }
    void off(unsigned n) { op1f_note_off(&CARD, n, OP1F_NOTE_NO_MIDI); }
};
extern "C" void tick(const Op1fTick *b) OP1F_NAMED("tick");
extern "C" void tick(const Op1fTick *b) {
    if (b->bytes < 32 || b->host)
        return;
    static unsigned seen;
    if (seen != epoch || !player.loop.size) {
        seen = epoch;
        player.reset();
    }
    unsigned h = held;
    int v[4] = {controls[0], controls[1], controls[2], controls[3]};
    Output sink;
    player.pulse(h ? int(h & 127) : -1, (h >> 8) & 127, v, b->jumped != 0, sink);
}
#endif

static void center(void *canvas, int x, int y, const char *text, unsigned color, int size) {
    int len = 0;
    while (text[len])
        ++len;
    op1f_paint_text(canvas, x - len * 3 * size, y, text, color, size);
}
static void number(char *s, int n) {
    if (n < 0) {
        *s++ = '-';
        n = -n;
    }
    int h = 0, t = 0;
    while (n >= 100) {
        ++h;
        n -= 100;
    }
    while (n >= 10) {
        ++t;
        n -= 10;
    }
    if (h)
        *s++ = '0' + h;
    if (t || h)
        *s++ = '0' + t;
    *s++ = '0' + n;
    *s = 0;
}
#if MULTI
#include "visual_math.h"
#include "twine24_page.h"
#endif
extern "C" void draw(const Op1fFrame *f) OP1F_NAMED("draw");
extern "C" void draw(const Op1fFrame *f) {
    static int ready;
    if (f->bytes < 40)
        return;
    if (!ready)
        ready = op1f_page_stand_in(&CARD, 0, 0);
#if MULTI
    static bool registered;
    if (!registered && op1f_extra_engine_twice)
        registered = op1f_extra_engine_twice(&CARD, "twine24") != 0;
    twine_meter::frame(f->ms, (shown & OP1F_SHOWN_OFF) != 0);
#endif
    if (f->page != &CARD || !f->canvas || !(shown & OP1F_SHOWN_UP))
        return;
    void *c = f->canvas;
#if MULTI
    twine24::visual = op1f_option(&CARD, 0) == 1;
    twine24::paintPage(c, place, shown, f->shift != 0, f);
#else
    const unsigned colors[] = {OP1F_COLOUR(86, 166, 240), OP1F_COLOUR(225, 157, 78),
                               OP1F_COLOUR(188, 193, 196), OP1F_COLOUR(250, 84, 68)};
    center(c, 240, 14, TITLE, 0xffff, 2);
    for (int i = 0; i < 4; ++i) {
        int x = i * 120 + 60, v = knobs[i].start;
#ifdef KIND_SEQUENCER
        v = controls[i];
#else
        op1f_param_heard(&CARD, 0, place, i, &v);
#endif
        int width = 0, scaled = v * 88;
        while (scaled >= knobs[i].top && width < 88) {
            scaled -= knobs[i].top;
            ++width;
        }
        char label[8];
#ifdef KIND_EFFECT
        unsigned was = op1f_mask();
        int delta = owner == place ? turns[i] : 0;
        turns[i] = 0;
        op1f_unmask(was);
        int extra = 0;
        if (delta && op1f_more_get(&CARD, 0, place, i, &extra) == 0)
            op1f_more_set(&CARD, 0, place, i, extra + delta);
        if (op1f_more_heard(&CARD, 0, place, i, &extra) == 0) {
            static const char *const names[] = {"freeze", "spread", "reverse", "density"};
            number(label, extra);
            center(c, x, 133, names[i], colors[i], 1);
            center(c, x, 148, label, 0xffff, 1);
        }
        if (i == 2)
            v -= 24;
        if (i == 1) {
            static const int ms[] = {46, 93, 186, 372};
            v = ms[(v * 4) >> 7];
        }
#endif
        number(label, v);
        center(c, x, 56, label, colors[i], 3);
        center(c, x, 108, knobs[i].label, 0xffff, 2);
        op1f_paint_box(c, x - 44, 90, 88, 3, 0x3186);
        if (width)
            op1f_paint_box(c, x - 44, 90, width, 3, colors[i]);
    }
    if (shown & OP1F_SHOWN_OFF)
        center(c, 240, 144, "switched off", colors[3], 1);
#endif
}
