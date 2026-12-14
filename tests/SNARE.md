# Twine24 v14 · Snare measurements

Run `./test.sh` to rebuild the v14 pack and reader and compare them with the release files. See [BUILD.md](../BUILD.md) for the toolchain and [TESTING.md](../TESTING.md) for what we’ve tried on the Field.

## What changed

Snare can play a second drum on the AUX output. When AUX mix and Width are both zero, nobody can hear it. v14 keeps the pitch, envelopes, oscillator phases and noise sequence running but skips the synthetic drum's output and filters. Both speakers get the same main sound. All six voices and their tails remain available.

If you turn either control up while a note rings, the filters start from rest and the blend fades in over 128 samples at 44.1 kHz, about 2.9 ms. The drum stays at its current point in the decay. This transition can sound slightly different. A hit that starts with AUX or Width up plays the full sound immediately. The new pack is 464,276 bytes, up 1,104 bytes from v13. It requests the same 17,984 bytes per voice.

After a shutdown the engine repeats its summaries every ten seconds. The USB reader waits for a repeat when it finds a growing log without measurements. It can save a shutdown warning on its own. If the log has lost the reason, check the red Twine24 row on PERFS before restarting.

## Six voices in the Blackfin simulator

Run `python3 tests/snare_load.py /path/to/bfin-elf-run` after the build. This uses the v13 test commit from Git history. Run it in a full clone. The first two cases use Snappy 50, Tone 40, Decay 100, AUX mix 0, Width 0, Tune 0 and Level 88. The pitches and rhythms are examples. The paired notes are spaced so two start while two are held and two are releasing. The chord repeats every 32 blocks.

| Snare test | v13 peak | v14 peak | Change |
|---|---:|---:|---:|
| Overlapping pairs | 197,110 | 152,652 | −22.6% |
| Repeated six-note chord | 214,031 | 169,461 | −20.8% |
| Snare preset | 185,183 | 141,486 | −23.6% |
| Chord at Tone 42 and Decay 50 | 213,674 | 169,155 | −20.8% |
| Staggered notes with AUX mix 49 | 184,052 | 184,820 | +0.4% |
| Full stereo width | 189,010 | 189,778 | +0.4% |

The figures are cycles per audio block for the voices and meter only. Using AUX or Width still costs about as much as in v13. The simulator excludes the Field's own processing. The v14 hardware test reached six voices and sounded clean. The settings at the peak differed from the earlier v13 session, so the figures above are from controlled simulator runs.

Across ten tests, 2,111,232 stereo frames matched v13 sample for sample. Two additional tests bring AUX or Width up mid-note. Including those tests, each Blackfin build matched its own desktop reference across 2,553,600 stereo frames. The desktop tests check both fade blocks, the following block, phase and envelope continuity and a new hit after a muted note. Run `node tests/reader.mjs` with the browser setup in BUILD.md to test report collection.

## Previous v13 comparison

These earlier results can be reproduced at [the v13 test commit](https://github.com/klaut/twine24/tree/f50f37570328f924bb133467b12bd0c9b12c37cd).

### What changed in v13

- When Tone mutes an overtone, keep its resonance moving and skip mixing the silent output. Turning Tone up during a note brings it back at the same point as in v12.
- Use paired multiplications in the shell filter when the existing bounds prove that the values fit. Keep the full calculation outside those bounds. Once the pitch sweep has finished, calculate both oscillator increments once per block. The release still runs sample by sample.
- Leave six voices, both outputs, the panel, model controls and preset values intact. The test pack uses 1,232 more bytes and requires the same working memory per voice.
- When the Field tells T1 the engine is off, mark the next set of summaries immediately and repeat that status in subsequent summaries. A report can now retain that observation even when the original warning is missing. The flag covers the engine as a whole and does not identify the cause. The reader also extracts timing information from Open Field’s engine warning when available.

### Reproduce the v12 and v13 comparison

In a checkout of that v13 commit, after `./test.sh`, run `python3 tests/snare_load.py /path/to/bfin-elf-run` with a GNU Blackfin simulator. The script checks the original v12 source from Git history. Run the reader checks with `node tests/reader.mjs` using the browser setup in BUILD.md.

The overlap case sets Snappy 50, Tone 40, Decay 100, AUX mix 49, Width 0, Tune 0 and Level 94. It starts six voices seven blocks apart and releases the first four after 42 blocks each. Two notes remain held. It restrikes one voice on block 160. The pitches and timing are examples because Twine24 does not log the notes you play.

| Simulated six-voice test | v12 average | v13 average | v12 peak | v13 peak |
|---|---:|---:|---:|---:|
| Overlapping notes | 196,347 | 171,290 | 204,228 | 184,053 |
| Simultaneous chord | 195,786 | 170,592 | 230,136 | 212,544 |
| Lower pitches | 196,608 | 171,342 | 203,809 | 183,595 |
| Preset | 166,115 | 150,287 | 207,144 | 185,184 |
| Full stereo width | 196,385 | 174,892 | 204,228 | 189,011 |
| Turning Tone during release | 195,779 | 171,996 | 204,228 | 184,014 |
| Rapid parameter changes | 206,012 | 195,887 | 233,874 | 227,256 |

The figures are cycles per audio block for rendering and the meter callback. The average starts at block 64. Peaks include every block. Both Blackfin builds matched the v12 desktop output across all 1,467,648 stereo frames. These timings exclude the rest of the instrument. The v13 hardware test still exceeded the Field’s audio budget with overlapping notes.
