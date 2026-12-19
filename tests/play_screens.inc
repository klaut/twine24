// Alternate the two Field pictures. A held picture can be two frames out
// of date. Compare every affected pixel with an independent full repaint.
static void compareScenes() {
    static unsigned short images[2][480 * 256];
    Op1fFrameHeld f{{sizeof(f), &CARD, framebuffer, 0, 0}, 0, 0};
    assert(!twine24::visual && !displayOption);
    displayOption = 1;
    visible(0, OP1F_SHOWN_UP);
    draw(&f.frame);
    assert(twine24::visual);
    // Physical turns alone bring up a readout. No event is consumed.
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
    // Sweep the orange knob. While the value is visible its waveform
    // must match the resting picture down to the last pixel.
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
            for (int y = 170; y < 256; ++y)
                assert(!framebuffer[256 * x + y]);
    }
    assert(skipped > 200);
    std::printf("Twine24: 3000 alternating pictures matched full renders, %u skipped.\n", skipped);
}
