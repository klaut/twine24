"""Build the Open Field panel manual from the same text as the listening guide."""

from guide_data import ROOT, models

s = """# twine24

A six-voice synth for OP-1 Field. Pick one of 24 sounds, from a simple bass note to a shower of ringing particles. Each has three controls for its own sound.

![Particles with extra space](pictures/playing.png)

[Listen to the examples and get the PDF](https://github.com/klaut/twine24/releases/tag/v12-beta)

## First note

`shift` + `1-8`

In Synth, press Shift and a spare slot number. Release Shift. Turn `blue` to **twine24** and `ochre` to **09 virtual analog**. Tap a piano key after each change to hear the sound.

Each slot can browse all 24 presets. Load one again to reset it. If the list is missing, wait until the first startup finishes and restart once more.

> Start with listening volume low. If a patch is quiet, check the volume knob and the patch Volume on T2 with Shift held.

## Turn the sound into something else

`shift` + `T1`

Select the engine this way to keep your slot’s envelope, effects and modulation. On T1 the large row shows the four controls you can turn now.

- `blue` picks a model. The three settings stay where they are.
- `ochre` selects the model’s harmonic character.
- `grey` shapes its timbre.
- `orange` changes its shape, motion or decay.

The numbered presets start with the three sound knobs at noon, main OUT, neutral tuning, full sustain, Level 95, T2 Volume at about 75 percent, and FX and LFO off. Plaits shares physical knobs across models. Noon is our starting point.

## Hold Shift on T1

![The four Shift controls on Particles](pictures/shift.png)

- `blue` blends from OUT at 0 to AUX at 100.
- `ochre` widens the sound. At 100, OUT is on the left and AUX on the right.
- `grey` changes Tune by up to two octaves either way. Zero keeps keyboard pitch.
- `orange` sets the engine level before the T2 envelope.

Release Shift to go back. The three numbers in each exercise below follow ochre, grey and orange in that order. Try them on a fresh preset.

"""
titles = [
    "Filter, distortion and FM",
    "Keys, pads and terrain",
    "Strings, steps and detune",
    "Folds, FM and vowels",
    "Partials, tables and chords",
    "Speech, swarms and noise",
    "Impacts, strings and resonators",
    "Kick, snare and hats",
]
for j, title in enumerate(titles):
    group = models[j * 3 : j * 3 + 3]
    span = group[0]["n"] + "-" + group[-1]["n"]
    s += f"## {span} / {title}\n\n![{', '.join(d['name'] for d in group)}](pictures/{span}.png)\n\n"
    for d in group:
        s += "### " + d["n"] + " " + d["name"] + "\n\n" + d["sound"] + "\n\n"
        for col, label, desc in zip(
            ["ochre", "grey", "orange"], d["labels"], d["knobs"]
        ):
            s += f"- `{col}` **{label}** {desc}\n"
        s += (
            "\n**AUX** "
            + d["aux"]
            + ".\n\n> "
            + d["note"]
            + "   /   "
            + " • ".join(map(str, d["target"]))
            + "\n> "
            + d["listen"]
            + "\n\n"
        )
s += """## Read the meter

![Example timing status on Particles](pictures/logged.png)

Look at the top left of T1 with Shift released.

- **v12** means this model has no reading yet.
- **v12 ...** means the timing changed since the last report.
- **v12 LOG** means the latest reading reached the logger.

**1V PK** on 19 and 23 is the highest cycle count for one voice since power-on. It cannot measure total CPU load or loudness. The screen pictures come from the display code. Their timing numbers are illustrative.

## If a sound stops

![Example of the switched off display](pictures/off.png)

If the unit responds, collect the report before restarting. If you need to start once without packs, hold `help` while powering on until the boot screen appears.

**No room** concerns pack memory. For a missing sound folder, check free user preset space. Under the usual limit you need 44 free slots for a new bank. It uses 24 and leaves 20. A custom limit can change this. Open Field preserves existing files and skips a twine24 folder you made yourself. Removing the pack can leave presets on disk.

## Share a test

Play normally. Mention model number, knob settings, effects, what you played and what you heard. Include the Field OS and Open Field version.

The optional report reader is in the [beta download](https://github.com/klaut/twine24/releases/tag/v12-beta). Leave the Field on and let the tails fade. Disconnect the installer tab. Open Twine24-Report.html locally in Chrome and use Read OP-1 & save report. Allow MIDI and SysEx, or drop an Open Field logs ZIP onto the reader.

Read the text summary before sharing it. Keep raw device logs private. [Report a finding](https://github.com/klaut/twine24/issues/new/choose)

## Credits

Twine24 by klaut adapts Emilie Gillet’s [Plaits synthesis code](https://github.com/pichenettes/eurorack/tree/f4cfa7697095a28d292bff758beb51deb49b5a86/plaits). The Field supplies the keyboard, envelope, effects and modulation. Filter behaviour, random textures and note tails can differ from the module. [Source and notices](https://github.com/klaut/twine24)
"""
(ROOT / "manual.md").write_text(s)
