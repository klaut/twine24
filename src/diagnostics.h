#pragma once
// Twine24 v18. Aggregate counters only. No audio, pitches, note lists or
// buffer addresses are kept. All storage is static and zeroed by the loader.
namespace twine_meter {
using Word = unsigned;
enum Phase { Attack, Held, Release };
struct Controls {
    Word a, b;
};
static inline Controls controls(const int *p) {
    // Values supplied by the base are bounded by the eight engine declarations.
    return {Word(p[1]) | Word(p[2]) << 8 | Word(p[3]) << 16 | Word(p[4]) << 24,
            Word(p[5]) | Word(p[6]) << 8 | Word(p[7]) << 16};
}
struct Summary {
    Word calls, starts, phase[3], one;
    Controls atOne;
    Word byCount[6], total, voices, onsets, tails;
    Controls atTotal;
    Word incomplete, maxVoices;
};
// 'pending' is a one-based list of models touched during this block.
// Both callbacks below are serial on the audio thread. The listening
// stage tells us when a block ends, even when all six voices are tails.
struct Batch {
    Word next, mask[2], count, sum, onsets, tails, highest;
    Controls atHighest;
};
static Batch batch[24];
static Word pending;
static bool ambiguous;
static volatile Summary sums[24];
static volatile Word revision[24], seenStage, combinedPeak;

static inline void copyControls(volatile Controls &dst, Controls value) {
    dst.a = value.a;
    dst.b = value.b;
}
// Odd while the audio thread is publishing a change. A reader can always
// skip a frame if interrupted, with no lock or waiting on either thread.
static inline void advance(Word i) { revision[i] = revision[i] + 1; }
static inline void record(const int *p, Word voice, Phase phase, Word before, Word after, Word slot = 0) {
    const Word i = Word(p[0]) - 1;
    if (i >= 24 || voice >= 6 || slot >= 8)
        return;
    const Word elapsed = after - before; // low cycle word wraps
    volatile Summary &s = sums[i];
    advance(i);
    s.calls = s.calls + 1;
    if (phase == Attack)
        s.starts = s.starts + 1;
    if (elapsed > s.phase[phase])
        s.phase[phase] = elapsed;
    if (elapsed > s.one) {
        s.one = elapsed;
        copyControls(s.atOne, controls(p));
    }
    Batch &b = batch[i];
    if (!b.count) {
        b.next = pending;
        pending = i + 1;
    }
    // A repeated voice before a boundary means the interval is ambiguous
    // (e.g. no listener slot). Still report individual voice times.
    // One byte per slot, with voices numbered 0..5.
    Word &mask = b.mask[slot >> 2];
    const Word bit = 1u << (((slot & 3) << 3) + voice);
    if (mask & bit) {
        s.incomplete = 1;
        ambiguous = true;
    } else {
        mask |= bit;
        ++b.count;
        b.sum += elapsed;
        b.onsets += phase == Attack;
        b.tails += phase == Release;
        if (elapsed > b.highest) {
            b.highest = elapsed;
            b.atHighest = controls(p);
        }
    }
    advance(i);
}
static inline void finish() {
    seenStage = 1;
    // Sum only voices rendered in this block. Peaks in different
    // models can occur at different times and must never be added.
    Word combined = 0;
    // A missed boundary affects the entire group. Keep per-voice
    // timings but never count any part of it as a complete block.
    const bool valid = !ambiguous;
    ambiguous = false;
    while (pending) {
        Word i = pending - 1;
        Batch &b = batch[i];
        pending = b.next;
        if (!valid) {
            advance(i);
            sums[i].incomplete = 1;
            advance(i);
        } else {
            combined += b.sum;
            volatile Summary &s = sums[i];
            advance(i);
            // v18 keeps the last bin for six or more voices. Also
            // report the actual maximum and count at the busiest block.
            const Word bin = b.count < 6 ? b.count - 1 : 5;
            if (b.count > s.maxVoices)
                s.maxVoices = b.count;
            if (b.sum > s.byCount[bin])
                s.byCount[bin] = b.sum;
            if (b.sum > s.total) {
                s.total = b.sum;
                s.voices = b.count;
                s.onsets = b.onsets;
                s.tails = b.tails;
                copyControls(s.atTotal, b.atHighest);
            }
            advance(i);
        }
        b.mask[0] = b.mask[1] = b.count = b.sum = b.onsets = b.tails = b.highest = 0;
    }
    if (combined > combinedPeak)
        combinedPeak = combined;
}
static Word peak(int model) { return sums[model - 1].one; }

// Screen thread only. The packet contains unsigned decimal fields and an
// explicit end marker, so a partial last log line is never decoded.
static bool snapshot(Word i, Summary &out, bool waitForMix) {
    const Word version = revision[i];
    if (version & 1)
        return false;
    const volatile Summary &s = sums[i];
    out.calls = s.calls;
    out.starts = s.starts;
    for (int j = 0; j < 3; ++j)
        out.phase[j] = s.phase[j];
    out.atOne = {s.atOne.a, s.atOne.b};
    for (int j = 0; j < 6; ++j)
        out.byCount[j] = s.byCount[j];
    out.voices = s.voices;
    out.onsets = s.onsets;
    out.tails = s.tails;
    out.atTotal = {s.atTotal.a, s.atTotal.b};
    out.incomplete = s.incomplete;
    out.maxVoices = s.maxVoices;
    // The last voice can be visible before meter_end publishes the
    // combined peak. Acknowledging its call count now would hide that
    // update until the next periodic report. Never wait on a lost stage.
    const volatile Batch &b = batch[i];
    if (b.count) {
        if (waitForMix && !out.incomplete) return false;
        out.incomplete = 1;
    }
    return revision[i] == version;
}
// The Field reports an engine shutdown on its display callback. Preserve
// this observation separately from the 24 played-model bits and repeat
// it with every later summary, even if the original log has rotated.
static bool engineOff;
static void emit(Word model, const Summary &s, bool complete) {
    const Word a = s.atOne.a, b = s.atOne.b, c = s.atTotal.a, d = s.atTotal.b;
    // One bit for each model seen during this boot. Repeated snapshots
    // let the reader find all the models after the log file rolls over.
    Word models = engineOff ? 1u << 24 : 0;
    for (int i = 0; i < 24; ++i)
        if (sums[i].calls)
            models |= 1u << i;
    op1f_log(3, "../src/twine24.cpp", 18,
             "M%u TW18 %u %u %u %u %u %u %u %u %u %u %u %u %u "
             "%u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u END",
             models, model, s.calls, s.starts, s.phase[0], s.phase[1], s.phase[2],
             a & 255, (a >> 8) & 255, (a >> 16) & 255, a >> 24,
             b & 255, (b >> 8) & 255, b >> 16,
             s.byCount[0], s.byCount[1], s.byCount[2], s.byCount[3], s.byCount[4], s.byCount[5],
             s.voices, s.onsets, s.tails,
             c & 255, (c >> 8) & 255, (c >> 16) & 255, c >> 24,
             d & 255, (d >> 8) & 255, d >> 16, unsigned(complete), s.maxVoices, complete ? combinedPeak : 0);
}
struct Timer {
    Word lastSeen, logged, changedAt, sentAt;
};
static Timer timers[24];
static Word cursor;
static const char *status(int model) {
    Word i = model - 1;
    if (!sums[i].calls)
        return "v18";
    return timers[i].logged == sums[i].calls ? "v18 LOG" : "v18 ...";
}
// Poll from the card frame, including when a different screen is up. Emit
// at most one line per frame. A model gets a first checkpoint, at most one
// each 10 s while playing, and a final one after 0.6 s of inactivity.
// Per-model rates also bound the number of lines from staccato playing.
static void frame(Word ms, bool off = false) {
    if (off && !engineOff) {
        engineOff = true;
        // Request a complete snapshot without waiting for the minute timer.
        // The usual one-row-per-frame limit still applies.
        for (Timer &t : timers)
            t.logged = 0;
    }
    for (int k = 0; k < 24; ++k) {
        Word i = cursor;
        cursor = i == 23 ? 0 : i + 1;
        Word count = sums[i].calls;
        Timer &t = timers[i];
        // After a shutdown the current log can roll over before USB
        // collection. Repeat sooner only while the engine is disabled.
        const Word repeat = engineOff ? 10000 : 60000;
        if (!count || (count == t.logged && ms - t.sentAt < repeat))
            continue;
        if (count != t.lastSeen) {
            t.lastSeen = count;
            t.changedAt = ms;
        }
        if (t.logged && (ms - t.sentAt < 2000 ||
                         (ms - t.changedAt < 600 && ms - t.sentAt < 10000)))
            continue;
        Summary s;
        bool listening = op1f_stage(&CARD, 1);
        if (!snapshot(i, s, listening && !engineOff))
            continue;
        emit(i + 1, s, seenStage && !s.incomplete && s.voices && listening);
        t.logged = s.calls;
        t.sentAt = ms;
        break;
    }
}
} // namespace twine_meter

extern "C" void meter_end(const Op1fBlock *) OP1F_NAMED("meter_end");
extern "C" void meter_end(const Op1fBlock *) {
    // Never read or change either channel. Use only the block boundary.
    twine_meter::finish();
}
