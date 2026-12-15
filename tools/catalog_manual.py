"""Build the Open Field manual, README table and detailed control reference."""

from guide_data import ROOT, models, plaits_map

mapping = plaits_map()
colours = ("Ochre", "Grey", "Orange")

# Open Field displays four columns at most. Keep the LED with the model
# in the first cell so Orange is visible on every row.
# Soft hyphens let narrow screens wrap long labels without changing
# their spelling or shortening them in the desktop view.
wraps = {
    "Resonance": "Reso\u00adnance", "Tone+FX": "Tone+\u200bFX",
    "Register": "Regis\u00adter", "Asymmetry": "Asym\u00admetry",
    "Feedback": "Feed\u00adback", "Centroid": "Cen\u00adtroid",
    "Inversion": "Inver\u00adsion", "Structure": "Struc\u00adture",
    "Hit+Drive": "Hit+\u200bDrive", "Material": "Mate\u00adrial",
}
s = """# Twine24

Twine24 is a port of Mutable Instruments’ Plaits for the OP-1 Field. You can play up to six notes at once. Each model has its own preset.

## Load a preset

1. In **Synth**, press **Shift + 1–8** to choose a slot. Release Shift.
2. Turn `blue` to **twine24**. Turn `ochre` to the preset you want.
3. Press **T1** to edit the sound.

Each preset starts with the three sound controls at **50** and Tune at **0**. The effect and LFO are off by default.

## T1 controls

Turn `blue` to change models and keep your settings. The other three knobs correspond to Harmonics, Timbre and Morph on Plaits.

T1 shows the control names for the selected model. On **19 Particles**, these are **Spread**, **Density** and **Space / Q**.

- `blue` **Model**
- `ochre` **Harmonics**
- `grey` **Timbre**
- `orange` **Morph**

![T1 on 19 Particles](pictures/playing.png)

## Hold Shift on T1

Hold **Shift** to adjust the mix, tuning and volume. Release Shift to return to the model controls.

- `blue` **AUX mix** blends the main output (OUT) and the second output (AUX).
- `ochre` **Width** sets the stereo separation.
- `grey` **Tune** transposes by up to 24 semitones in either direction.
- `orange` **Level** sets the synth volume.

With **Width** at 0, both channels use the same mix. Set **AUX mix** to 0 for OUT, 50 for an equal mix or 100 for AUX.

With **Width** at 100, OUT goes to the left channel and AUX to the right.

![Shift controls on 19 Particles](pictures/shift.png)

## Plaits to Twine24

Twine24 includes all 24 Plaits models. Models **01–08** were introduced in Plaits 1.2. Models **09–24** are the original 16.

On **T1**, turn `blue` to select a model. The tables below show what each of the other three knobs controls.

If you use Plaits, the first column also shows the LED colour and position, counting from the top.

"""
for start in range(0, 24, 8):
    s += f"## Models {start + 1:02}–{start + 8:02}\n\n"
    s += "| Twine24 | Ochre | Grey | Orange |\n|---|---|---|---|\n"
    for i in range(start, start + 8):
        m = models[i]
        led = mapping[i][0].replace(" ", "\u00a0")
        cells = [wraps.get(label, label) for label in m["labels"]]
        s += f"| **{m['n']} {m['name']}** ({led}) | " + " | ".join(cells) + " |\n"
    s += "\n"
    if start == 0:
        s += "On models **03–05**, `ochre` selects one of 32 FM patches. The new patch applies to the next note you play.\n\n"

s += """## Using Twine24 on the Field

Use **T2** for the envelope, **T3** for effects and **T4** for the LFO. To keep the envelope and effects from another synth, press **Shift + T1** and select **twine24**.

The keyboard controls pitch and triggers notes. Twine24 uses the Field’s modulation controls in place of CV inputs. It doesn’t support drone mode or custom Plaits data.

## Presets and volume

**Missing presets?** After installation, give the Field a few seconds to save the presets, then restart it.

To **reset a model**, press **Shift + 1–8** in Synth and reload its numbered preset.

**Preset volume** is separate from Level on T1. To adjust it, hold Shift on T2 and turn `orange`.

[Controls for each model](https://github.com/klaut/twine24/blob/main/docs/sounds.md) · [PDF manual](https://github.com/klaut/twine24/blob/main/Twine24.pdf) · [Report a problem](https://github.com/klaut/twine24/issues/new/choose)
"""
(ROOT / "manual.md").write_text(s)

# Keep the README table in the same order as the pack's model selector.
readme = ROOT / "README.md"
text = readme.read_text()
start = text.index("| Plaits LED |")
end = text.index("\n\n", start)
table = ["| Plaits LED | Twine24 | Ochre | Grey | Orange |", "|---|---|---|---|---|"]
for (led, _), model in zip(mapping, models):
    name = f"{model['n']} {model['name']}"
    anchor = name.lower().replace(" ", "-")
    link = f"[{name}](docs/sounds.md#{anchor})"
    table.append("| " + " | ".join([led, link, *model["labels"]]) + " |")
readme.write_text(text[:start] + "\n".join(table) + text[end:])

details = [
    "# Twine24 controls",
    "On **T1**, turn **blue** to select a model. The tables show the label and function of each knob.",
    "| | Blue | Ochre | Grey | Orange |\n|---|---|---|---|---|\n"
    "| T1 | Model | Harmonics | Timbre | Morph |\n"
    "| Hold Shift | AUX mix | Width | Tune | Level |",
    "With **Width** at 0, set **AUX mix** to 0 for OUT or 100 for AUX.",
    "[Find a model](../README.md#plaits-to-twine24) · [Shift controls](../manual.md#hold-shift-on-t1)",
]
for i, m in enumerate(models):
    if i % 3 == 0:
        span = f"{m['n']}-{models[i+2]['n']}"
        details.append(f"![Models {span} on T1](../pictures/{span}.png)")
    led, name = mapping[i]
    details.extend([f"## {m['n']} {m['name']}", f"Plaits · {led} · {name}"])
    cells = [f"**{label}**" for label in m["labels"]]
    details.append("| " + " | ".join(colours) + " |\n|---|---|---|\n"
                   "| " + " | ".join(cells) + " |\n| " + " | ".join(m["knobs"]) + " |")
    details.append("**AUX** · " + m["aux"] + ".")
(ROOT / "docs/sounds.md").write_text("\n\n".join(details) + "\n")
