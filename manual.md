# Twine24

Twine24 is a six-voice port of Mutable Instruments’ Plaits for the OP-1 Field. Each of the 24 models has its own preset.

## Load a preset

1. In **Synth**, press **Shift + 1–8** to choose a slot. Release Shift.
2. Select **twine24** with `blue` and a preset with `ochre`.
3. Press **T1** to edit the sound.

Each preset starts with Harmonics, Timbre and Morph at **50** and Tune at **0**.

## T1 · Plaits controls

- `blue` **Model** changes the model without resetting the other controls.
- `ochre` **Harmonics**
- `grey` **Timbre**
- `orange` **Morph**

T1 shows what each Plaits control does for the selected model.

On **19 Particles**, **Spread** sets the pitch range, **Density** sets the particle rate and **Space / Q** adjusts reverb below 50 and filter resonance above 50.

![T1 on 19 Particles](pictures/playing.png)

## Hold Shift on T1

Hold **Shift** to adjust the output and tuning. Release it to return to the model controls.

- `blue` **AUX mix** blends the two Plaits outputs. With Width at 0, AUX mix 0 selects OUT and 100 selects AUX.
- `ochre` **Width** sets stereo separation. At 0 both channels use the same mix. At 100 OUT goes left and AUX goes right.
- `grey` **Tune** transposes by up to 24 semitones in either direction.
- `orange` **Level** sets the synth volume.

![Shift controls on 19 Particles](pictures/shift.png)

## Plaits to Twine24

Count the LEDs on Plaits from the top. The third red LED is **19 Particles**. The original 16 models start at **09 Virtual analog**. Models **01–08** were added in Plaits 1.2.

The last column lists the T1 controls in knob order, `ochre`, `grey`, then `orange`.

## Yellow LEDs · 01 to 08

Models **03–05** each have 32 FM patches. Select a patch with `ochre`. The change takes effect on the next note.

| Plaits | Twine24 | T1 controls |
|---|---|---|
| **1** · Analog waves with a filter | **01 Filtered analog** | Resonance · Cutoff · Shape |
| **2** · Phase distortion and modulation | **02 Phase distortion** | Ratio · Index · Skew |
| **3** · 6-operator FM · basses and synths | **03 Six operator A** | Patch · Bright · Speed |
| **4** · 6-operator FM · keys, plucks and percussion | **04 Six operator B** | Patch · Bright · Speed |
| **5** · 6-operator FM · organs, pads, strings and brass | **05 Six operator C** | Patch · Bright · Speed |
| **6** · Wave terrain | **06 Wave terrain** | Terrain · Radius · Offset |
| **7** · String machine | **07 String machine** | Chord · Tone+FX · Register |
| **8** · Square waves and arpeggios | **08 Chiptune** | Chord · Pattern · Wave |

## Green LEDs · 09 to 16

| Plaits | Twine24 | T1 controls |
|---|---|---|
| **1** · Classic analog waves | **09 Virtual analog** | Detune · Pulse · Saw |
| **2** · Waveshaping and wavefolding | **10 Waveshaping** | Shaper · Fold · Asymmetry |
| **3** · 2-operator FM | **11 Two operator FM** | Ratio · Index · Feedback |
| **4** · Granular formant synthesis | **12 Granular formants** | Ratio · Formant · Shape |
| **5** · Harmonic oscillator | **13 Additive** | Bumps · Centroid · Slope |
| **6** · Wavetable synthesis | **14 Wavetable** | Bank · Row · Column |
| **7** · Four-note chords | **15 Chords** | Chord · Inversion · Wave |
| **8** · Speech synthesis | **16 Speech** | Voice · Register · Sound |

## Red LEDs · 17 to 24

| Plaits | Twine24 | T1 controls |
|---|---|---|
| **1** · Swarm of sawtooth waves | **17 Swarm** | Spread · Density · Length |
| **2** · Filtered noise | **18 Filtered noise** | Mode · Clock · Resonance |
| **3** · Dust passing through filters | **19 Particles** | Spread · Density · Space / Q |
| **4** · Inharmonic string modelling | **20 Inharmonic string** | Material · Bright · Decay |
| **5** · Modal resonator | **21 Modal resonator** | Structure · Bright · Decay |
| **6** · Analog bass drum | **22 Bass drum** | Hit+Drive · Tone · Decay |
| **7** · Analog snare drum | **23 Snare drum** | Snappy · Tone · Decay |
| **8** · Analog hi-hat | **24 Hi-hat** | Noise · Cutoff · Decay |

## What changes on the Field?

The keyboard sets pitch and triggers notes. Use **T2** for the envelope, **T3** for effects and **T4** for the LFO.

Twine24 uses the Field’s modulation controls in place of CV inputs. It doesn’t support drone mode or loading custom Plaits data.

## Presets and volume

**Keep the current envelope and effects** by selecting **twine24** with **Shift + T1**. To reset the controls, reload a numbered preset with **Shift + 1–8**.

**Missing presets?** After installation, give the Field a few seconds to save them, then restart it.

**Preset volume** is separate from Level. On T2, hold Shift and turn `orange` to adjust Volume.

[Controls for each model](https://github.com/klaut/twine24/blob/main/docs/sounds.md) · [PDF manual](https://github.com/klaut/twine24/blob/main/Twine24.pdf) · [Report a problem](https://github.com/klaut/twine24/issues/new/choose)
