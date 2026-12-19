// Compare the displayed selection with the engine, including the boundaries
// between words and the continuous voice blend. The DSP stores zero-based IDs.
static void selectorChecks() {
    using namespace twine24;
    auto sweep = [](int model, int key, int h, int count) {
        int prior = 0;
        for (int value = 0; value <= 100; ++value) {
            auto c = choice(model, key, value, key == 1 ? value : h);
            assert(c.count == count && c.number <= count);
            assert(c.number == prior || c.number == prior + 1);
            assert(c.position() >= 0 && c.position() <= 100);
            if (count == 32) assert(patch(model - 1, value) == 32 * (model - 3) + c.number - 1);
            if (model != 16 && count == 11) assert(c.number == 1 + Voice::selectStep(value * 1122, 0, 10));
            if (count == 12) assert(c.number == 1 + Voice::selectStep(value * 1200, 0, 11));
            prior = c.number;
        }
        assert(prior == count);
    };
    for (int bank = 3; bank <= 5; ++bank) sweep(bank, 1, 0, 32);
    for (int model : {7, 8, 15}) sweep(model, 1, 0, 11);
    sweep(8, 2, 0, 12);
    assert(!std::strcmp(patch_names[patch(3, 0)], "E.PIANO 1"));
    assert(!std::strcmp(patch_names[patch(3, 6)], "FENDER 1"));
    assert(choice(4, 1, 0, 0).number == 1 && choice(4, 1, 6, 6).number == 2);
    Voice voice{};
    int lastBank = 0;
    for (int ochre = 0; ochre <= 100; ++ochre) {
        voice.H = mi::percent(ochre);
        auto bank = choice(16, 1, ochre, ochre);
        if (bank.count && bank.number != lastBank) {
            assert(bank.count == 5 && bank.number == ++lastBank);
            int length = word_banks[lastBank] - word_banks[lastBank - 1];
            sweep(16, 3, ochre, length);
        }
        for (int morph = 0; morph <= 100; ++morph) {
            voice.M = mi::percent(morph);
            auto item = choice(16, 3, morph, ochre);
            if (bank.count) {
                assert(voice.speechWord() == word_banks[lastBank - 1] + item.number - 1);
            } else {
                assert(!item.count && item.number == morph && voice.speechWord() < 0);
            }
        }
    }
    assert(lastBank == 5);
    for (int id : {20, 21}) {
        for (int raw = 0; raw <= 100; ++raw) {
            auto reading = choice(id, 3, raw, 50);
            assert(!reading.count && reading.number == 100 - raw);
            assert(reading.position() == 100 - raw);
            assert(choice(id, 7, raw, 50).number == raw);
        }
    }
}

// Compare every possible two-pixel segment against Open Field's line
// renderer, including the exact half-way cases in both directions.
static void plotChecks() {
    for (int pen = 1; pen <= 4; ++pen)
        for (int rise = -88; rise <= 88; ++rise) {
            op1f_paint_box(framebuffer, 96, 0, 32, 212, 0);
            twine24::plotSegment(framebuffer, 100, 105, 105 + rise, 0xffff, pen);
            op1f_paint_line(framebuffer, 120, 105, 122, 105 + rise, pen, 0xffff);
            for (int x = 96; x < 108; ++x)
                assert(!std::memcmp(&framebuffer[(479 - x) * 256],
                                    &framebuffer[(459 - x) * 256], 212 * sizeof(short)));
        }
    unsigned painted, refused;
    op1f_paint_take(0, &painted, &refused);
    assert(painted && !refused);
    std::memset(framebuffer, 0, sizeof framebuffer);
}

// Alternate the two Field pictures. A held picture can be two frames out
// of date. Compare every affected pixel with an independent full repaint.
static void compareScenes() {
    selectorChecks();
    plotChecks();
    static unsigned short images[2][480 * 256];
    Op1fFrameHeld f{{sizeof(f), &CARD, framebuffer, 0, 0}, 0, 0};
    assert(!twine24::visual && !displayOption);
    displayOption = 1;
    visible(0, OP1F_SHOWN_UP);
    draw(&f.frame);
    assert(twine24::visual);
    // The icon stays in place on all four panels, even with
    // the longest model names and a pending or completed log.
    std::memset(framebuffer, 0, sizeof framebuffer);
    // Check the mark including its four dots. The space between the
    // mark and the numbered title stays clear on both layers.
    auto stamp = [](int x, int y, int w, int h, const unsigned short *pixels) {
        for (int row = 0; row < h; ++row)
            for (int col = 0; col < w; ++col)
                framebuffer[(479 - x - col) * 256 + y + row] = pixels[row * w + col];
    };
    stamp(8, 6, 38, 20, twine24::signature::mark);
    std::memcpy(images[0], framebuffer, sizeof framebuffer);
    for (int id = 1; id <= 24; ++id) {
        values[0] = id;
        char prefix[3];
        std::snprintf(prefix, sizeof prefix, "%02d", id);
        const char *title = twine24::titles[id - 1];
        const int start = 225 - 6 * int(std::strlen(title));
        assert(start >= 120);
        std::memset(framebuffer, 0, sizeof framebuffer);
        op1f_paint_text(framebuffer, start, 9, prefix, twine24::grey, 2);
        op1f_paint_text(framebuffer, start + 30, 9, title, twine24::ink, 2);
        for (int x = 120; x < 365; ++x) {
            int i = (479 - x) * 256;
            std::memcpy(images[0] + i, framebuffer + i, 28 * sizeof(short));
        }
        auto &meter = twine_meter::sums[id - 1];
        auto &timer = twine_meter::timers[id - 1];
        for (int panel = 0; panel < 4; ++panel) {
            twine24::visual = panel >= 2;
            for (int phase = 0; phase < 3; ++phase) {
                meter.calls = phase;
                timer.logged = phase == 2 ? 2 : 0;
                std::memset(framebuffer, 0, sizeof framebuffer);
                twine24::paintPage(framebuffer, 0, OP1F_SHOWN_UP, panel & 1, &f.frame);
                for (int x = 0; x < 365; ++x) {
                    int i = (479 - x) * 256;
                    assert(!std::memcmp(framebuffer + i, images[0] + i, 28 * sizeof(short)));
                }
                unsigned accepted, refused;
                op1f_paint_take(0, &accepted, &refused);
                assert(accepted && !refused);
            }
        }
        meter.calls = timer.logged = 0;
    }
    // The two resonators display damping, inverse to the stored Morph.
    // Reuse a picture while switching models at a fixed encoder position.
    for (int raw : {0, 25, 50, 75, 100}) {
        values[3] = raw;
        bool retain = false;
        for (int model : {19, 20, 21, 22, 21, 9}) {
            values[0] = model;
            const bool damp = model == 20 || model == 21;
            const int amount = damp ? 100 - raw : raw;
            f.held = retain;
            if (!retain) std::memset(framebuffer, 0, sizeof framebuffer);
            twine24::paintPage(framebuffer, 0, OP1F_SHOWN_UP, false, &f.frame);
            retain = true;
            auto at = [](int x, int y) { return framebuffer[(479 - x) * 256 + y]; };
            const int width = (amount * 230 + 128) >> 8;
            for (int x = 0; x < 90; ++x)
                assert(at(375 + x, 206) == (x < width ? twine24::accent[3] : twine24::rule));
            if (damp) {
                int peak = 0, tail = 0;
                for (int x = 376; x < 470; ++x)
                    for (int y = 32; y < 119; ++y)
                        if (at(x, y) == twine24::accent[3]) {
                            peak = std::max(peak, std::abs(75 - y));
                            if (x >= 440) tail = std::max(tail, std::abs(75 - y));
                        }
                assert(peak >= 30);
                if (amount == 100) assert(tail <= 1);
                if (amount == 50) assert(tail > 1 && tail < 10);
                if (amount == 0) assert(tail >= 34);
            }
            unsigned accepted, refused;
            op1f_paint_take(0, &accepted, &refused);
            assert(accepted && !refused);
        }
    }
    f.held = 0;
    // Help and Shift+Help must continue to reach the Field unchanged.
    for (unsigned action : {1u, 2u, 3u}) {
        Op1fInput help{40, action, 0, 0, 0, 0, unsigned(action == 2), 1};
        assert(!turn_hint(&help));
    }
    // Physical turns alone highlight a readout. No event is consumed.
    for (unsigned i = 0; i < 8; ++i) {
        Op1fInput e{40, OP1F_TURN, i & 3, -1024, 0, 0, i >> 2, 0};
        assert(!turn_hint(&e) && !twine24::turnFocus(100, e.shift));
        e.mine = 1;
        assert(!turn_hint(&e));
        const unsigned start = 0xffffff00u, duration = i ? 600 : 500;
        assert(twine24::turnFocus(start, e.shift) == i + 1);
        assert(twine24::turnFocus(start + duration - 1, e.shift) == i + 1);
        assert(!twine24::turnFocus(start + duration, e.shift));
        assert(!turn_hint(&e));
        assert(!twine24::turnFocus(400, !e.shift));
    }
    // Sweep the orange knob. Highlighting the value leaves the waveform intact.
    values[0] = 9;
    values[1] = values[2] = 50;
    for (int m = 0; m <= 100; ++m) {
        values[3] = m;
        Op1fInput turn{40, OP1F_TURN, 3, 1024, 0, 0, 0, 1};
        assert(!turn_hint(&turn));
        f.frame.ms = unsigned(m) * 1000;
        for (int j = 0; j < 2; ++j) {
            std::memset(framebuffer, 0, sizeof framebuffer);
            twine24::paintPage(framebuffer, 0, OP1F_SHOWN_UP, false, &f.frame);
            if (!j) std::memcpy(images[0], framebuffer, sizeof framebuffer);
            for (int x = 24; x < 472; ++x) {
                int at = (479 - x) * 256;
                assert(!std::memcmp(framebuffer + at + 28, images[0] + at + 28, 96 * sizeof(short)));
            }
            for (int x = 0; x <= 92; x += 2) {
                int k = ((x * 1024 / 92) & 511) >> 1;
                int sample = m < 48 ? twine24::variable_saw[257 * m + k]
                                    : (k < twine24::saw_edge[m - 48] ? twine24::saw_ramp[k] : 19114);
                int gain = mi::limit((32767 - mi::percent(m)) * 8, 655, 32767);
                int y = 75 - (mi::mul(sample, gain) >> 9);
                assert(framebuffer[(479 - 376 - x) * 256 + y] == twine24::accent[3]);
            }
            f.frame.ms += 600;
        }
    }
    unsigned cleared, rejected;
    op1f_paint_take(0, &cleared, &rejected);
    assert(!rejected);
    unsigned seed = 1, skipped = 0;
    auto rnd = [&]() {
        seed = seed * 1664525u + 1013904223u;
        return seed >> 16;
    };
    for (int i = 0; i < 3000; ++i) {
        unsigned side = i & 1;
        f.picture = side;
        f.held = i > 1 && i % 113 != 0 && holds;
        holds = 0;
        if (f.held)
            std::memcpy(framebuffer, images[side], sizeof framebuffer);
        else
            std::memset(framebuffer, 0, sizeof framebuffer);
        f.frame.ms = 0xffffff00u + i * 44u;
        int step = i % 100;
        if (!step) values[0] = (i / 100) % 24 + 1;
        if (step == 41) values[0] = 24 - (i / 100) % 24;
        if (step == 89) values[0] = 19;
        if (step == 92) values[0] = 9;
        if (step == 94) values[0] = 21;
        if (step == 96) values[0] = 9;
        if (step % 13 == 0) f.frame.shift ^= 1;
        if ((step % 24 == 1 || step % 24 == 3) && values[0] != 19) {
            Op1fInput turn{40, OP1F_TURN, rnd() % 4, 1024, 0, 0, f.frame.shift, 1};
            assert(!turn_hint(&turn));
        }
        if (step % 10 < 6) {
            int k = 1 + rnd() % 7;
            values[k] = i % 3 == 0 ? 0 : i % 3 == 1 ? knobs[k].top : int(rnd() % (knobs[k].top + 1));
        }
        auto &meter = twine_meter::sums[values[0] - 1];
        meter.calls = (step / 8) % 3;
        twine_meter::timers[values[0] - 1].logged = meter.calls == 2 ? 2 : 0;
        auto renderScreen = [&]() {
            displayOption = step < 89 || step >= 94;
            draw(&f.frame);
            assert(twine24::visual == bool(displayOption));
            unsigned painted, refused;
            op1f_paint_take(0, &painted, &refused);
            assert(!refused);
            return painted;
        };
        unsigned count = renderScreen();
        assert(holds == unsigned(displayOption));
        if (displayOption) {
            const unsigned badge = f.frame.shift ? twine24::accent[1] : 0;
            assert(framebuffer[(479 - 391) * 256 + 21] == badge);
            for (int k = 0; k < 4; ++k)
                assert(framebuffer[(479 - 18 - k * 120) * 256 + 205]);
        }
        if (!count) {
            assert(f.held);
            ++skipped;
        }
        std::memcpy(images[side], framebuffer, sizeof framebuffer);
        std::memset(framebuffer, 0, sizeof framebuffer);
        f.held = 0;
        assert(renderScreen());
        if (std::memcmp(images[side], framebuffer, sizeof framebuffer)) {
            for (int j = 0; j < 480 * 256; ++j)
                if (images[side][j] != framebuffer[j]) {
                    std::fprintf(stderr, "Mismatch frame %d model %d at (%d,%d), hint %u\n", i,
                                 values[0], 479 - (j >> 8), j & 255, twine24::focus);
                    std::abort();
                }
        }
        for (int x = 0; x < 480; ++x)
            for (int y = displayOption ? 224 : 170; y < 256; ++y)
                assert(!framebuffer[256 * x + y]);
    }
    assert(skipped > 200);
    std::printf("Twine24: 3000 alternating pictures matched full renders, %u skipped.\n", skipped);
}
