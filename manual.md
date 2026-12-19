# Twine24

Twine24 is a port of Mutable Instruments’ Plaits for the OP-1 Field. You can play up to six notes at once. Each model has its own preset.

## Load a preset

1. In **Synth**, press **Shift + 1–8** to choose a slot. Release Shift.
2. Turn `blue` to **twine24**. Turn `ochre` to the preset you want.
3. Press **T1** to edit the sound.

Each preset starts with Tune at **0**. The effect and LFO are off by default.

## T1 controls

The Twine24 icon is at the top left. The model number and name are in the middle. Turn `blue` to change models and keep your settings. The other three knobs correspond to Harmonics, Timbre and Morph on Plaits.

T1 shows the control names for the selected model. On **09 Virtual analog**, these are **Detune**, **Pulse** and **Saw**.

- `blue` **Model**
- `ochre` **Harmonics**
- `grey` **Timbre**
- `orange` **Morph**

When a knob selects an item, the number shows its place in the list.

- **03–05** · Turn ochre to select **Patch 1–32**. On **04**, patch 1 is **E.PIANO 1** and patch 2 is **FENDER 1**. Play a new note after changing patches.
- **07, 08 and 15** · Ochre selects **Chord 1–11**. On **08**, grey selects **Pattern 1–12**.
- **16 Speech** · Turn ochre to blend the voices. Keep turning to select **Bank 1–5**. Orange then selects a **Word** from that bank.

## Visual display

Each of the 24 models has its own picture. Turn a knob to see its value and how it changes the model. The three bars at the top right show the Plaits bank. The coloured dot on the left shows the LED position. Hold Shift to see the four extra controls.

![09 Virtual analog](pictures/play-analog.png)

**09 Virtual analog**

**Detune** sets the pitch difference between the two oscillators. At 50 the two pitches match.

**Pulse** changes the upper wave from a narrow pulse to a square. Above 50 it adds hard sync.

**Saw** is Morph on Plaits. The lower wave starts as a triangle. At 50 it’s a sawtooth. Turn further to widen the notch. Near 100 the saw fades out.

**21 Modal resonator** shows the spacing of the resonances on the left, brightness in the middle and decay on the right.

## Hold Shift on T1

Hold **Shift** to see the four mix and tuning controls. Release it to bring back the model controls.

![The four shifted controls on Virtual analog](pictures/play-shift.png)

In **Visual**, the two bars show the OUT and AUX mix. The speakers move apart as Width increases. The grey wave shows the pitch shift. The orange bars show the Level setting.

- `blue` **AUX mix** blends the main output (OUT) and the second output (AUX).
- `ochre` **Width** sets the stereo separation.
- `grey` **Tune** transposes by up to 24 semitones in either direction.
- `orange` **Level** sets the synth volume.

With **Width** at 0, both channels use the same mix. Set **AUX mix** to 0 for OUT, 50 for an equal mix or 100 for AUX.

At **Width 100**, OUT goes left and AUX goes right. Turn Width down to blend them again.

**03–05 Six operator** send the same signal to both outputs. AUX mix and Width make no audible difference on these models.

## Plaits to Twine24

Twine24 includes all 24 Plaits models. Models **01–08** were introduced in Plaits 1.2. Models **09–24** are the original 16.

On **T1**, turn `blue` to select a model. The tables below show what each of the other three knobs controls.

If you use Plaits, the first column also shows the LED colour and position, counting from the top.

## Models 01–08

| Twine24 | Ochre | Grey | Orange |
|---|---|---|---|
| **01 Filtered analog** (Yellow 1) | Reso­nance | Cutoff | Shape |
| **02 Phase distortion** (Yellow 2) | Ratio | Index | Skew |
| **03 Six operator A** (Yellow 3) | Patch | Bright | Speed |
| **04 Six operator B** (Yellow 4) | Patch | Bright | Speed |
| **05 Six operator C** (Yellow 5) | Patch | Bright | Speed |
| **06 Wave terrain** (Yellow 6) | Terrain | Radius | Offset |
| **07 String machine** (Yellow 7) | Chord | Tone+​FX | Regis­ter |
| **08 Chiptune** (Yellow 8) | Chord | Pattern | Wave |

On models **03–05**, `ochre` selects one of 32 FM patches. The new patch applies to the next note you play.

## Models 09–16

| Twine24 | Ochre | Grey | Orange |
|---|---|---|---|
| **09 Virtual analog** (Green 1) | Detune | Pulse | Saw |
| **10 Waveshaping** (Green 2) | Shaper | Fold | Asym­metry |
| **11 Two operator FM** (Green 3) | Ratio | Index | Feed­back |
| **12 Granular formants** (Green 4) | Ratio | Formant | Shape |
| **13 Additive** (Green 5) | Bumps | Cen­troid | Slope |
| **14 Wavetable** (Green 6) | Bank | Row | Column |
| **15 Chords** (Green 7) | Chord | Inver­sion | Wave |
| **16 Speech** (Green 8) | Voice | Regis­ter | Sound |

## Models 17–24

| Twine24 | Ochre | Grey | Orange |
|---|---|---|---|
| **17 Swarm** (Red 1) | Spread | Density | Length |
| **18 Filtered noise** (Red 2) | Mode | Clock | Reso­nance |
| **19 Particles** (Red 3) | Spread | Density | Space / Q |
| **20 Inharmonic string** (Red 4) | Mate­rial | Bright | Damp |
| **21 Modal resonator** (Red 5) | Struc­ture | Bright | Damp |
| **22 Bass drum** (Red 6) | Hit+​Drive | Tone | Decay |
| **23 Snare drum** (Red 7) | Snappy | Tone | Decay |
| **24 Hi-hat** (Red 8) | Noise | Cutoff | Decay |

On **20 Inharmonic string** and **21 Modal resonator**, turn orange clockwise for less damping and a longer ring. **Damp 100** is shortest. **Damp 0** is longest. The orange bar shows how much damping you’ve applied.

Set **AUX mix** and **Width** to 0 and hold a key to check the decay. AUX carries only the pluck or strike. **T2 Release** controls how quickly the note fades after you let go.

## Using Twine24 on the Field

Use **T2** for the envelope, **T3** for effects and **T4** for the LFO. To keep the envelope and effects from another synth, press **Shift + T1** and select **twine24**.

The keyboard controls pitch and triggers notes. Twine24 uses the Field’s modulation controls in place of CV inputs. It doesn’t support drone mode or custom Plaits data.

## Presets and volume

**Missing presets?** After installation, give the Field a few seconds to save the presets, then restart it.

To **reset a model**, press **Shift + 1–8** in Synth and reload its numbered preset.

**Preset volume** is separate from Level on T1. To adjust it, hold Shift on T2 and turn `orange`.

**Classic view.** Press **Shift + COM**, then **T1**. Open **PACKS**. Turn **ochre** to **twine24** and click it. Turn **orange** to set **Display** to **Classic**. Choose **Visual** to switch back.

[Controls for each model](https://github.com/klaut/twine24/blob/main/docs/sounds.md) · [PDF manual](https://github.com/klaut/twine24/blob/main/Twine24.pdf) · [Report a problem](https://github.com/klaut/twine24/issues/new/choose)
