<p align="center"><img src="pictures/twine24.png" width="174" alt="Four interwoven waves in the Field encoder colours"></p>

# Twine24

**Twine24 is a port of Mutable Instruments’ Plaits for the OP-1 Field.** It runs on Open Field and includes all 24 models. You can play up to six notes at once.

**[Download twine24.pack · v18](https://github.com/klaut/twine24/releases/download/v18/twine24.pack)** · [Listen and get started](https://klaut.github.io/twine24/)

On an OP-1 Field running OS 1.7.3 with Open Field, look for **Twine24** in [Packs](https://lap0573.github.io/open-field/).

**New in v18** · Visual shows what each knob changes. The six-operator FM models use less CPU, and the inharmonic string rings longer. Patch and chord numbers now match the choices on T1.

**New to [Open Field](https://github.com/LaP0573/open-field)?** Follow the [setup guide](https://github.com/LaP0573/open-field/blob/main/docs/guide.md) first. Open Field installs and updates the shared `base.pack` for you.

[Find a Plaits model](#plaits-to-twine24) · [Illustrated guide](Twine24.pdf) · [Manual](manual.md) · [All v18 files in one ZIP](https://github.com/klaut/twine24/releases/download/v18/Twine24-v18.zip)

## Hear the sounds before you install

[Twine24-Sounds.html](https://github.com/klaut/twine24/releases/download/v18/Twine24-Sounds.html) includes two audio examples for each model. Download it and open it in a browser. No Field connection is needed.

| T1 · Model controls | Hold Shift on T1 |
|---|---|
| ![Particles with Spread at 64, Density at 34 and Space / Q at 16](pictures/playing.png) | ![AUX mix, Width and Tune at 0, Level at 95](pictures/shift.png) |

## Install and play

1. Twine24 is a community pack. Back up your work first and only install packs you trust.
2. Plug the Field into your computer by USB. Click **connect** in the [installer](https://lap0573.github.io/open-field/), then open **Packs** and add **Twine24**. If you downloaded the file, use **Add your own** and select `twine24.pack` instead.
3. Check the list of changes, send them and follow the prompts on the Field. Wait for the installer to verify the transfer.
4. Once the Field has started, give it a few seconds to save the presets. Turn it off and on once more.
5. In **Synth**, press **Shift + 1–8** to choose a slot. Release Shift. Turn **blue** to **twine24** and **ochre** to the preset you want. Press **T1** to edit it.

## Plaits to Twine24

Twine24 includes all 24 Plaits models. Models **01–08** were introduced in [Plaits 1.2](https://pichenettes.github.io/mutable-instruments-documentation/modules/plaits/firmware/). Models **09–24** are the [original 16](https://pichenettes.github.io/mutable-instruments-documentation/modules/plaits/manual/#synthesis-models).

On **T1**, turn **blue** to select a model. The table shows what the other three knobs control. Select a model name for the full list of controls and its AUX output.

If you use Plaits, the first column gives the colour and position of the LED, counting from the top.

| Plaits LED | Twine24 | Ochre | Grey | Orange |
|---|---|---|---|---|
| Yellow 1 | [01 Filtered analog](docs/sounds.md#01-filtered-analog) | Resonance | Cutoff | Shape |
| Yellow 2 | [02 Phase distortion](docs/sounds.md#02-phase-distortion) | Ratio | Index | Skew |
| Yellow 3 | [03 Six operator A](docs/sounds.md#03-six-operator-a) | Patch | Bright | Speed |
| Yellow 4 | [04 Six operator B](docs/sounds.md#04-six-operator-b) | Patch | Bright | Speed |
| Yellow 5 | [05 Six operator C](docs/sounds.md#05-six-operator-c) | Patch | Bright | Speed |
| Yellow 6 | [06 Wave terrain](docs/sounds.md#06-wave-terrain) | Terrain | Radius | Offset |
| Yellow 7 | [07 String machine](docs/sounds.md#07-string-machine) | Chord | Tone+FX | Register |
| Yellow 8 | [08 Chiptune](docs/sounds.md#08-chiptune) | Chord | Pattern | Wave |
| Green 1 | [09 Virtual analog](docs/sounds.md#09-virtual-analog) | Detune | Pulse | Saw |
| Green 2 | [10 Waveshaping](docs/sounds.md#10-waveshaping) | Shaper | Fold | Asymmetry |
| Green 3 | [11 Two operator FM](docs/sounds.md#11-two-operator-fm) | Ratio | Index | Feedback |
| Green 4 | [12 Granular formants](docs/sounds.md#12-granular-formants) | Ratio | Formant | Shape |
| Green 5 | [13 Additive](docs/sounds.md#13-additive) | Bumps | Centroid | Slope |
| Green 6 | [14 Wavetable](docs/sounds.md#14-wavetable) | Bank | Row | Column |
| Green 7 | [15 Chords](docs/sounds.md#15-chords) | Chord | Inversion | Wave |
| Green 8 | [16 Speech](docs/sounds.md#16-speech) | Voice | Register | Sound |
| Red 1 | [17 Swarm](docs/sounds.md#17-swarm) | Spread | Density | Length |
| Red 2 | [18 Filtered noise](docs/sounds.md#18-filtered-noise) | Mode | Clock | Resonance |
| Red 3 | [19 Particles](docs/sounds.md#19-particles) | Spread | Density | Space / Q |
| Red 4 | [20 Inharmonic string](docs/sounds.md#20-inharmonic-string) | Material | Bright | Damp |
| Red 5 | [21 Modal resonator](docs/sounds.md#21-modal-resonator) | Structure | Bright | Damp |
| Red 6 | [22 Bass drum](docs/sounds.md#22-bass-drum) | Hit+Drive | Tone | Decay |
| Red 7 | [23 Snare drum](docs/sounds.md#23-snare-drum) | Snappy | Tone | Decay |
| Red 8 | [24 Hi-hat](docs/sounds.md#24-hi-hat) | Noise | Cutoff | Decay |

On models **03–05**, turn **ochre** to select patch **1–32**. On **04**, patch 1 is **E.PIANO 1** and patch 2 is **FENDER 1**. Play a new note to use the new patch.

## Changing models and presets

- Turn **blue** on T1 to change models and keep your settings.
- Load a preset with **Shift + 1–8** to restore that model’s starting settings. Tune is **0**. FX and LFO are off by default.
- To use Twine24 with another synth’s envelope and effects, press **Shift + T1** and select **twine24**.

## T1 controls

| | Blue | Ochre | Grey | Orange |
|---|---|---|---|---|
| T1 | Model | Harmonics | Timbre | Morph |
| Hold Shift | AUX mix | Width | Tune | Level |

On **20 Inharmonic string** and **21 Modal resonator**, turn orange clockwise for less damping and a longer ring. **Damp 100** is shortest. **Damp 0** is longest. The orange bar shows how much damping you’ve applied.

**AUX mix** blends the two Plaits outputs. **Width** sets their stereo separation. **Tune** transposes in semitones. **Level** sets the synth volume. [More on the Shift controls](manual.md#hold-shift-on-t1)

## Troubleshooting

- **Too quiet?** Check the main volume. Then go to T2, hold Shift and turn orange to raise the preset’s Volume.
- **Engine there but no presets?** If Twine24 appears under Shift + T1, restart the Field once more. Open Field normally needs 44 free user preset slots to add 24 sounds and leave 20 free. A custom preset limit can change that. Open Field leaves existing files alone and skips a twine24 folder you made yourself.
- **Need to start without packs?** Hold Help while switching on until the startup screen appears. This skips packs for one start. You can remove Twine24 in the installer. Its presets can stay on disk.

## How close is it to Plaits?

Twine24 follows the [Plaits model order](https://github.com/pichenettes/eurorack/blob/f4cfa7697095a28d292bff758beb51deb49b5a86/plaits/dsp/voice.cc#L40-L65) and [LED colours](https://github.com/pichenettes/eurorack/blob/f4cfa7697095a28d292bff758beb51deb49b5a86/plaits/ui.cc#L129-L137). The port uses fixed-point arithmetic for the Field’s processor. The Field handles the keyboard, envelope and effects. The filters, speech, random generators and envelopes differ from the original firmware. This version doesn’t support custom Plaits data, CV patching or the module’s continuous drone mode.

The sound guide uses the same synthesis code on a computer, with a short fade added to each clip. The clips exclude the Field’s envelope, mixer and effects. The screens in the guide come from the pack’s display code.

## Report a problem

How does the volume compare with your other synths? Can you play a chord with your favourite effect on? [Tell me what you heard](https://github.com/klaut/twine24/issues/new/choose) and which preset you used. A sentence or two is enough.

If you’d like to include a timing report, download the [v18 report reader](https://github.com/klaut/twine24/releases/download/v18/Twine24-Report.html). It works with v10–v18. [See what we’ve tested and how to save a report](TESTING.md).

## For contributors

[Build and verify](BUILD.md) · [Open Field listing](docs/twine24.json) · [Release notes](changes.json) · [MIT license](LICENSE) · [Third-party notices](NOTICES.md)

Twine24 by [klaut](https://github.com/klaut) uses [Plaits](https://github.com/pichenettes/eurorack/tree/f4cfa7697095a28d292bff758beb51deb49b5a86/plaits), [stmlib](https://github.com/pichenettes/stmlib) and the [Open Field](https://github.com/LaP0573/open-field) pack interface. This community project is unaffiliated with the original instrument makers. The repository contains no stock firmware.
