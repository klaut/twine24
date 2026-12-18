// Synthetic cycle values exercise the actual audio and display collectors.
// The resulting two log lines also drive the offline reader test.
static void clearMeters() {
    using namespace twine_meter;
    for (int i = 0; i < 24; ++i) {
        std::memset(const_cast<Summary *>(&sums[i]), 0, sizeof(Summary));
        revision[i] = 0;
        timers[i] = {};
        batch[i] = {};
    }
    pending = 0;
    ambiguous = false;
    seenStage = 0;
    combinedPeak = 0;
    engineOff = false;
    cursor = 0;
    reports.clear();
    stageOn = true;
}
static void testDiagnostics() {
    using namespace twine_meter;
    int a[] = {19, 40, 40, 50, 0, 0, 24, 75};
    int b[] = {23, 40, 50, 40, 0, 0, 24, 75};
    Op1fFrame hidden = {40, nullptr, nullptr, 0, 0};
    draw(&hidden);
    assert(reports.empty());
    record(a, 0, Attack, 0xfffffff0u, 43665);
    record(b, 1, Attack, 0, 56129);
    assert(reports.empty());
    meter_end(nullptr);
    assert(sums[18].byCount[0] == 43681 && sums[22].byCount[0] == 56129);
    assert(combinedPeak == 99810);
    a[1] = 100;
    a[6] = 0;
    for (unsigned i = 0; i < 6; i++)
        record(a, i, i == 0 ? Attack : i < 3 ? Held : Release, 10, 30010 + i);
    meter_end(nullptr);
    assert(sums[18].byCount[5] == 180015 && sums[18].voices == 6);
    assert(sums[18].tails == 3 && sums[18].onsets == 1);
    assert(sums[18].phase[Held] == 30002 && sums[18].phase[Release] == 30005);
    assert(!strcmp(status(19),"v18 ..."));
    // No visible T1 page or canvas needed. One line per frame.
    draw(&hidden);
    assert(reports.size() == 1 && !strcmp(status(19),"v18 LOG"));
    draw(&hidden);
    assert(reports.size() == 2);
    assert(reports[0] == "M4456448 TW18 19 7 2 43681 30002 30005 40 40 50 0 0 24 75 43681 0 0 0 0 180015 6 1 3 100 40 50 0 0 0 75 1 6 180015 END");
    assert(reports[1] == "M4456448 TW18 23 1 1 56129 0 0 40 50 40 0 0 24 75 56129 0 0 0 0 0 1 1 0 40 50 40 0 0 24 75 1 1 180015 END");
    FILE *sample = fopen("build/diagnostics-fixture.txt", "w");
    assert(sample);
    for (const auto &s : reports)
        fprintf(sample, "  30.012.123: I twine24[18]: %s\n", s.c_str());
    fclose(sample);
    record(b, 0, Release, 0, 60000);
    meter_end(nullptr);
    frame(20);
    frame(1999);
    assert(reports.size() == 2);
    frame(2000);
    assert(reports.size() == 3 && reports.back().find("56129 0 60000") != std::string::npos);
    for (unsigned t = 2100; t <= 12000; t += 100) {
        record(b, 0, Held, 0, 30000);
        meter_end(nullptr);
        frame(t);
    }
    assert(reports.size() == 4);
    frame(20000);
    assert(reports.size() == 4);
    // If a frame falls between the last voice and the mix boundary,
    // LOG must not claim a final total with an older block peak.
    clearMeters();
    record(a, 0, Attack, 0, 5000);
    frame(0);
    assert(reports.empty());
    record(a, 1, Attack, 0, 6000);
    meter_end(nullptr);
    frame(16);
    assert(reports.size()==1 && reports[0].find(" 0 11000 0 0 0 0 2 2 0 ")!=std::string::npos);
    record(a, 1, Held, 0, 16000);
    frame(11016);
    assert(reports.size()==1);
    meter_end(nullptr);
    frame(11032);
    assert(reports.size()==2 && reports.back().find(" 16000 11000 ")!=std::string::npos);
    clearMeters();
    record(a, 0, Attack, 0, 5000);
    frame(0, true);
    assert(reports.size() == 1 && reports[0].find(" 0 0 END") != std::string::npos);
    // No reliable block totals when listeners are full or a boundary is lost.
    clearMeters();
    stageOn = false;
    record(b, 1, Held, 0, 10000);
    record(b, 1, Release, 0, 12000);
    frame(0xffffff00u);
    assert(reports.size() == 1 && reports[0].find(" 0 0 END") != std::string::npos);
    meter_end(nullptr);
    assert(!sums[22].total && sums[22].incomplete);
    record(b, 1, Attack, 0, 45000);
    meter_end(nullptr);
    frame(100);
    frame(2100);
    assert(reports.size() == 2 && peak(23) == 45000);
    clearMeters();
    // A missing end marker affects every slot in the batch, regardless
    // of which model was last. A complete model with a sum above the
    // all-slot peak would be rejected by the report reader.
    for (int order : {0,1}) {
        if (order) record(b, 1, Attack, 0, 24000, 7);
        record(a, 0, Attack, 0, 5000, 5);
        record(a, 0, Held, 0, 7000, 5);
        if (!order) record(b, 1, Attack, 0, 24000, 7);
        meter_end(nullptr);
        assert(!combinedPeak && sums[18].incomplete && sums[22].incomplete);
        assert(!sums[22].total && peak(23) == 24000);
        frame(1);
        frame(2);
        assert(reports.size() == 2);
        for (const auto &line : reports)
            assert(line.find(" 0 0 0 END") != std::string::npos);
        // A subsequent valid group can still set a real peak.
        record(b, 0, Held, 0, 20000, 7);
        record(a, 0, Release, 0, 30000, 5);
        meter_end(nullptr);
        assert(combinedPeak == 50000 && sums[22].total == 20000);
        clearMeters();
    }
    // Attack, key-up, continued tail, retrigger and a very short note.
    int audio[256];
    Slot testSlot{};
    Op1fVoiceBlock block = {52,0,0,128,88200,audio,b,21426141,0x70000000,5,0,0,&testSlot};
    for (int event : {5, 0, 2, 0, 1, 3, 0}) {
        block.events = event;
        render(&block);
        meter_end(nullptr);
    }
    assert(sums[22].calls == 7 && sums[22].starts == 3 && testSlot.awake == 2);
    for (Word phase : sums[22].phase) assert(phase);
    clearMeters();
    for (int i = 1; i <= 24; ++i) {
        a[0] = i;
        record(a, 0, Attack, 0, 10000 + i);
        meter_end(nullptr);
    }
    for (int i = 0; i < 50; ++i) draw(&hidden);
    assert(reports.size() == 24);
    frame(59999);
    assert(reports.size() == 24);
    for (int i = 0; i < 48; ++i) frame(60000);
    assert(reports.size() == 48);
    for (int i = 0; i < 24; ++i) {
        assert(reports[i].find("M16777215 TW18 ") == 0);
        assert(reports[i] == reports[i+24]);
    }
    for (int i = 0; i < 48; ++i) frame(60010, true);
    assert(reports.size() == 72);
    for (int i = 48; i < 72; ++i)
        assert(reports[i].find("M33554431 TW18 ") == 0);
    frame(70009, false);
    assert(reports.size() == 72);
    frame(70010, false);
    assert(reports.size() == 73 && reports.back().find("M33554431 TW18 ") == 0);
    for (int i = 1; i <= 24; ++i) assert(peak(i) == unsigned(10000 + i));
    clearMeters();
    puts("Diagnostics: all models, overlap, attack/release, rollover, busy and idle export, hidden page and unavailable stage passed");
}
