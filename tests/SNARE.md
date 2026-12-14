# Twine24 v13 · Local Snare test

The public beta is still v12. The files at the repository root belong to that release. Run `./test.sh` to build the v13 test pack and its matching reader under `build/v13`. Don't mix the new pack with the old reader.

## What changed

- When Tone mutes an overtone, keep its resonance moving and skip mixing the silent output. Turning Tone up during a note brings it back at the same point as in v12.
- Use paired multiplications in the shell filter when the existing bounds prove that the values fit. Keep the full calculation outside those bounds. Once the pitch sweep has finished, calculate both oscillator increments once per block. The release still runs sample by sample.
- Leave six voices, both outputs, the panel, model controls and preset values intact. The test pack uses 1,232 more bytes and requires the same working memory per voice.
- When the Field tells T1 the engine is off, mark the next set of summaries immediately and repeat that status in subsequent summaries. A report can now retain that observation even when the original warning is missing. The flag covers the engine as a whole and does not identify the cause. The reader also extracts timing information from Open Field’s engine warning when available.

## Reproduce the comparison

After `./test.sh`, run `python3 tests/snare_load.py /path/to/bfin-elf-run` with a GNU Blackfin simulator. The script checks the original v12 source from Git history. Run the reader checks with `node tests/reader.mjs` using the browser setup in BUILD.md.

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

The figures are cycles per audio block for rendering and the meter callback. The average starts at block 64. Peaks include every block. Both Blackfin builds matched the v12 desktop output across all 1,467,648 stereo frames. These timings exclude the rest of the instrument. Only a test on the Field can tell us whether the shutdown still happens.
