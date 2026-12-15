"""Build the Open Field manual and the detailed control reference."""

from guide_data import ROOT, models, plaits_map

# Open Field renders the four-colour lists as knob legends.
s = """# Twine24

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

"""

mapping = plaits_map()
for bank, colour in enumerate(("Yellow", "Green", "Red")):
    offset = bank * 8
    s += f"## {colour} LEDs · {offset + 1:02} to {offset + 8:02}\n\n"
    if bank == 0:
        s += "Models **03–05** each have 32 FM patches. Select a patch with `ochre`. The change takes effect on the next note.\n\n"
    s += "| Plaits | Twine24 | T1 controls |\n|---|---|---|\n"
    for j in range(8):
        i = offset + j
        m = models[i]
        controls = " · ".join(m["labels"])
        s += f"| **{j+1}** · {mapping[i][1]} | **{m['n']} {m['name']}** | {controls} |\n"
    s += "\n"

s += """## What changes on the Field?

The keyboard sets pitch and triggers notes. Use **T2** for the envelope, **T3** for effects and **T4** for the LFO.

Twine24 uses the Field’s modulation controls in place of CV inputs. It doesn’t support drone mode or loading custom Plaits data.

## Presets and volume

**Keep the current envelope and effects** by selecting **twine24** with **Shift + T1**. To reset the controls, reload a numbered preset with **Shift + 1–8**.

**Missing presets?** After installation, give the Field a few seconds to save them, then restart it.

**Preset volume** is separate from Level. On T2, hold Shift and turn `orange` to adjust Volume.

[Controls for each model](https://github.com/klaut/twine24/blob/main/docs/sounds.md) · [PDF manual](https://github.com/klaut/twine24/blob/main/Twine24.pdf) · [Report a problem](https://github.com/klaut/twine24/issues/new/choose)
"""
(ROOT / "manual.md").write_text(s)

details = ["# Twine24 controls",
           "On T1, blue selects the model. Ochre, grey and orange correspond to Harmonics, Timbre and Morph on Plaits.",
           "[Back to the Plaits model map](../README.md#plaits-to-twine24)"]
for i, m in enumerate(models):
    if i % 3 == 0:
        span = f"{m['n']}-{models[i+2]['n']}"
        details.append(f"![Models {span} on T1](../pictures/{span}.png)")
    led, name = mapping[i]
    details.extend([f"## {m['n']} {m['name']}", f"Plaits · {led} · {name}"])
    details.append("\n".join(f"- **{colour} · {label}** {desc}"
                             for colour, label, desc in zip(["Ochre", "Grey", "Orange"], m["labels"], m["knobs"])))
    details.append("**AUX** · " + m["aux"] + ".")
(ROOT / "docs/sounds.md").write_text("\n\n".join(details) + "\n")
