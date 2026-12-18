// The host can reuse voice number 0 on several different slots in a single block.
static void testIndependentSlots() {
    using namespace twine_meter;
    assert(registrations == 2);
    static const unsigned ids[] = {5, 7, 0};
    static int pcm[3][16][256];
    static Slot voices[3];
    int out[256];
    // A freshly allocated voice must not leak the last slot's filter,
    // delay, oscillator or random state. Try every ordered model pair.
    static Slot reused, blank;
    for (int prev=1; prev<=24; ++prev) for (int next=1; next<=24; ++next) {
        int params[] = {prev,89,89,81,80,73,24,96};
        Op1fVoiceBlock b = {52, 7, 0, 128, 88200, out, params, 27101020, 0x65000000, 0, 0, 0, &reused};
        for (int j=0; j<24; ++j) {
            b.events = j == 0 ? OP1F_VOICE_BEGINS | OP1F_VOICE_FRESH : 0;
            render(&b);
            meter_end(nullptr);
        }
        blank = {};
        params[0] = next;
        params[1] = 35;
        b.step = 16851031;
        for (int j=0; j<32; ++j) {
            b.events = j == 0 ? OP1F_VOICE_BEGINS | OP1F_VOICE_FRESH :
                       j == 20 ? OP1F_VOICE_ENDS : 0;
            int expected[256];
            b.state = &blank;
            b.out = expected;
            render(&b);
            meter_end(nullptr);
            b.state = &reused;
            b.out = out;
            render(&b);
            meter_end(nullptr);
            assert(!std::memcmp(out, expected, sizeof(out)));
        }
    }
    for (int first = 0; first <= 24; ++first) {
        int knobs[3][8] = {{first ? first : 1, 73, 54, 9, 0, 0, 24, 95},
                           {first ? first : 4, 0, 47, 56, 50, 35, 24, 90},
                           {first ? first : 21, 25, 45, 71, 25, 70, 24, 80}};
        auto run = [&](int row, int j) {
            Op1fVoiceBlock block = {52, ids[row], 0, 128, 88200, out, knobs[row],
                unsigned(8100000 + 5200100 * row), 0x60000000, 0, 0, 0, &voices[row]};
            block.events = !j ? OP1F_VOICE_BEGINS | OP1F_VOICE_FRESH :
                            j == 6 + row ? OP1F_VOICE_ENDS : j == 12 && !row ? OP1F_VOICE_BEGINS : 0;
            render(&block);
        };
        clearMeters();
        for (int row = 0; row < 3; ++row)
            for (int j = 0; j < 16; ++j) {
                run(row, j);
                meter_end(nullptr);
                std::copy(out, out + 256, pcm[row][j]);
            }
        clearMeters();
        for (int j = 0; j < 16; ++j) {
            for (int row = 2; row >= 0; --row) {
                run(row, j);
                assert(!std::memcmp(out, pcm[row][j], sizeof(out)));
            }
            meter_end(nullptr);
        }
        for (auto &k : knobs) {
            auto &s = sums[k[0]-1];
            assert(!s.incomplete && s.maxVoices == (first ? 3u : 1u));
        }
    }
    clearMeters();
    int p[] = {19, 50, 50, 50, 0, 0, 24, 95};
    for (unsigned slot : ids)
        for (unsigned v = 0; v < 6; ++v)
            record(p, v, v == 0 ? Attack : Release, 0, 8000, slot);
    meter_end(nullptr);
    auto &s = sums[18];
    assert(!s.incomplete && s.maxVoices == 18 && s.voices == 18 && s.byCount[5] == 144000);
    assert(s.tails == 15 && s.onsets == 3);
    frame(0);
    assert(reports.size() == 1 && reports[0].find(" 1 18 144000 END") != std::string::npos);
    FILE *file = fopen("build/diagnostics-slots.txt", "w");
    assert(file);
    fprintf(file, "twine24[18]: %s\n", reports[0].c_str());
    fclose(file);
    record(p, 6, Held, 0, 100, 0);
    record(p, 0, Held, 0, 100, 8);
    assert(s.calls == 18);
    for (unsigned slot : {0u, 7u, 7u}) record(p, 5, Held, 0, 100, slot);
    meter_end(nullptr);
    assert(s.incomplete && !s.byCount[1] && combinedPeak == 144000);
    clearMeters();
    puts("Independent slots match isolated renders across all 24 models. Meter distinguishes 18 voices.");
}
