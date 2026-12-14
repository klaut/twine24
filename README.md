<p align="center"><img src="pictures/twine24.png" width="174" alt="Four interwoven waves in the Field encoder colours"></p>

# Twine24

**Twine24 is a port of Mutable Instruments’ Plaits for the OP-1 Field.** It runs on Open Field and gives you all 24 Plaits models, with up to six voices.

**[Download twine24.pack · v14 beta](https://github.com/klaut/twine24/releases/download/v14-beta/twine24.pack)**

Tested on OP-1 Field OS 1.7.3 with Open Field 0.50. If you already use Open Field, add `twine24.pack` with **Packs → +** in the [installer](https://lap0573.github.io/open-field/). That’s the only file you need. You can update an earlier version in place.

**New to [Open Field](https://github.com/LaP0573/open-field)?** Follow the [setup guide](https://github.com/LaP0573/open-field/blob/main/docs/guide.md) first. Open Field installs and updates the shared `base.pack` for you.

[Find a Plaits model](#plaits-to-twine24) · [Illustrated guide](Twine24.pdf) · [Manual](manual.md) · [All v14 files in one ZIP](https://github.com/klaut/twine24/releases/download/v14-beta/Twine24-v14-beta.zip)

## How do the sounds compare to the original Plaits?

Download [Twine24-Sounds.html](https://github.com/klaut/twine24/releases/download/v14-beta/Twine24-Sounds.html) and open it in your browser. Pick **19 Particles** and click **Play preset**, then **Play variation**. Listen for the gaps between the drops and the echoes that fill them. You can try all 24 sounds this way, even without a Field.

| T1 · Shaping the drops | Hold Shift · Mixing the outputs |
|---|---|
| ![Particles with Spread at 64, Density at 34 and Space / Q at 16](pictures/playing.png) | ![AUX mix, Width and Tune at 0, Level at 95](pictures/shift.png) |

## Install and play

1. Twine24 is a community beta. Back up your work first and only install packs you trust.
2. Plug the Field into your computer by USB. Click **connect** in the [installer](https://lap0573.github.io/open-field/), then **Packs → +** and choose `twine24.pack`. You can update an earlier version in place.
3. Check the list of changes, send them and press **T1** on the Field to confirm. Wait for the installer to verify the transfer.
4. Once the Field has started, give it a few seconds to save the presets. Turn it off and on once more.
5. Press **Synth**. Hold **Shift** and press any sound key from **1 to 8**. Choose a slot you’re happy to change. Let go of Shift, turn **blue** to **twine24** and use **ochre** to pick a sound. Tap a piano key to hear it.

Try **19 particles**. Hold a key and turn **grey** down until you hear individual drops. Turn **orange** slowly to the left to hear the echoes. Now turn it back past the middle and listen to each drop ring.

## Plaits to Twine24

Find the colour and position of the lit LED on Plaits, counting from the top. For example, the third red LED is **19 particles**. Click a preset name for a short listening exercise.

The eight models added in [Plaits 1.2](https://pichenettes.github.io/mutable-instruments-documentation/modules/plaits/firmware/) come first. If you know the [original 16 models](https://pichenettes.github.io/mutable-instruments-documentation/modules/plaits/manual/#synthesis-models), start at **09 virtual analog**.

On T1, **blue** selects the model. **Ochre** does the job of **Harmonics**, **grey** is **Timbre** and **orange** is **Morph**. The last three columns show what the Field calls each knob.

Hold **Shift** on T1 and turn **blue** to blend the main sound with AUX, **ochre** to adjust stereo width, **grey** to transpose in semitones or **orange** to set the synth’s level.

| Plaits LED | Plaits sound | Twine24 preset | Ochre | Grey | Orange |
|---|---|---|---|---|---|
| Yellow 1 | Analog waves with a filter | [01 filtered analog](manual.md#01-filtered-analog) | Resonance | Cutoff | Shape |
| Yellow 2 | Phase distortion and modulation | [02 phase distortion](manual.md#02-phase-distortion) | Ratio | Index | Skew |
| Yellow 3 | 6-operator FM · basses and synths | [03 six operator a](manual.md#03-six-operator-a) | Patch | Bright | Speed |
| Yellow 4 | 6-operator FM · keys, plucks and percussion | [04 six operator b](manual.md#04-six-operator-b) | Patch | Bright | Speed |
| Yellow 5 | 6-operator FM · organs, pads, strings and brass | [05 six operator c](manual.md#05-six-operator-c) | Patch | Bright | Speed |
| Yellow 6 | Wave terrain | [06 wave terrain](manual.md#06-wave-terrain) | Terrain | Radius | Offset |
| Yellow 7 | String machine | [07 string machine](manual.md#07-string-machine) | Chord | Tone+FX | Register |
| Yellow 8 | Square waves and arpeggios | [08 chiptune](manual.md#08-chiptune) | Chord | Pattern | Wave |
| Green 1 | Classic analog waves | [09 virtual analog](manual.md#09-virtual-analog) | Detune | Pulse | Saw |
| Green 2 | Waveshaping and wavefolding | [10 waveshaping](manual.md#10-waveshaping) | Shaper | Fold | Asymmetry |
| Green 3 | 2-operator FM | [11 two operator fm](manual.md#11-two-operator-fm) | Ratio | Index | Feedback |
| Green 4 | Granular formant synthesis | [12 granular formants](manual.md#12-granular-formants) | Ratio | Formant | Shape |
| Green 5 | Harmonic oscillator | [13 additive](manual.md#13-additive) | Bumps | Centroid | Slope |
| Green 6 | Wavetable synthesis | [14 wavetable](manual.md#14-wavetable) | Bank | Row | Column |
| Green 7 | Four-note chords | [15 chords](manual.md#15-chords) | Chord | Inversion | Wave |
| Green 8 | Speech synthesis | [16 speech](manual.md#16-speech) | Voice | Register | Sound |
| Red 1 | Swarm of sawtooth waves | [17 swarm](manual.md#17-swarm) | Spread | Density | Length |
| Red 2 | Filtered noise | [18 filtered noise](manual.md#18-filtered-noise) | Mode | Clock | Resonance |
| Red 3 | Dust passing through filters | [19 particles](manual.md#19-particles) | Spread | Density | Space / Q |
| Red 4 | Inharmonic string modelling | [20 inharmonic string](manual.md#20-inharmonic-string) | Material | Bright | Decay |
| Red 5 | Modal resonator | [21 modal resonator](manual.md#21-modal-resonator) | Structure | Bright | Decay |
| Red 6 | Analog bass drum | [22 bass drum](manual.md#22-bass-drum) | Hit+Drive | Tone | Decay |
| Red 7 | Analog snare drum | [23 snare drum](manual.md#23-snare-drum) | Snappy | Tone | Decay |
| Red 8 | Analog hi-hat | [24 hi-hat](manual.md#24-hi-hat) | Noise | Cutoff | Decay |

Each of the three six-operator FM models has 32 patches. Turn **ochre** to pick one, then play a new note to hear it.

## Two ways to change sounds

- **Start fresh.** Press **Shift + 1–8** in Synth and load a numbered preset. All three sound knobs start at 50, Tune is 0, and effects and the LFO are off.
- **Keep your settings.** Turn **blue** on T1 to change the model and leave the other knobs where they are. If you’re coming from a different synth, **Shift + T1** lets you choose Twine24 and keep the slot’s envelope, volume and effects.

Hold **Shift** on T1 to see **AUX mix**, **Width**, **Tune** and **Level**. Most models have two outputs. On **20 inharmonic string**, for example, you hear the ringing string at AUX mix 0. Turn it up to 100 and play the same key to hear just the pluck.

## If something seems wrong

- **Too quiet?** Check the main volume. Then go to T2, hold Shift and turn orange to raise the preset’s Volume.
- **Engine there but no presets?** If you see Twine24 under Shift + T1, try the extra restart in step 4. Open Field normally needs 44 free user preset slots to add 24 sounds and leave 20 free. A custom preset limit can change that. Open Field leaves existing files alone and skips a twine24 folder you made yourself.
- **Need to start without packs?** Hold Help while switching on until the startup screen appears. This skips packs for one start. You can remove Twine24 in the installer. Its presets can stay on disk.

## How close is it to Plaits?

Twine24 follows the [Plaits model order](https://github.com/pichenettes/eurorack/blob/f4cfa7697095a28d292bff758beb51deb49b5a86/plaits/dsp/voice.cc#L40-L65) and [LED colours](https://github.com/pichenettes/eurorack/blob/f4cfa7697095a28d292bff758beb51deb49b5a86/plaits/ui.cc#L129-L137). The port uses fixed-point arithmetic for the Field’s processor. The Field handles the keyboard, envelope and effects. You may hear differences in the filters, speech, random sounds and the way notes start and fade. This version doesn’t support custom Plaits data, CV patching or the module’s continuous drone mode.

The sound guide uses the same synthesis code on a computer, with a short fade added to each clip. You’ll hear the Field’s own envelope, mixer and effects when you play the instrument. The screens in the guide come from the pack’s display code.

## Help test the beta

How does the volume compare with your other synths? Can you play a chord with your favourite effect on? [Tell me what you heard](https://github.com/klaut/twine24/issues/new/choose) and which preset you used. A sentence or two is enough.

If you’d like to include a timing report, download the [v14 report reader](https://github.com/klaut/twine24/releases/download/v14-beta/Twine24-Report.html). It works with v10–v14. [See what we’ve tested and how to save a report](TESTING.md).

## For contributors

[Build and verify](BUILD.md) · [Catalog entry for review](docs/twine24.json) · [Release notes](changes.json) · [MIT license](LICENSE) · [Third-party notices](NOTICES.md)

Twine24 by [klaut](https://github.com/klaut) uses [Plaits](https://github.com/pichenettes/eurorack/tree/f4cfa7697095a28d292bff758beb51deb49b5a86/plaits), [stmlib](https://github.com/pichenettes/stmlib) and the [Open Field](https://github.com/LaP0573/open-field) pack interface. This community project is unaffiliated with the original instrument makers. The repository contains no stock firmware. Twine24 is awaiting submission to the Open Field catalog. For now, use the **+** button to add the pack yourself.
