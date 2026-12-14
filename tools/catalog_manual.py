"""Build the Open Field panel manual from the same text as the listening guide."""

from guide_data import ROOT, models

s = """# twine24

Twine24 is a port of Mutable Instruments’ Plaits for the OP-1 Field. It includes all 24 models. Each model has its own preset. You can play up to six notes at once.

Try **19 Particles**. Hold a key and turn grey down until you can hear individual drops. Turn orange to the left to hear the echoes between them.

![Particles with Spread at 64, Density at 34 and Space / Q at 16](pictures/playing.png)

[Open the illustrated guide](https://github.com/klaut/twine24/blob/main/Twine24.pdf) · [Find a model by its Plaits LED](https://github.com/klaut/twine24#plaits-to-twine24)

## Choose a preset

`shift` + `1-8`

1. Press **Synth**. Hold `shift` and press one of the eight sound keys. Choose a slot you’re happy to change.
2. Let go of `shift`. Turn `blue` to find the **twine24** folder.
3. Turn `ochre` to browse the 24 presets. Tap a piano key to hear each sound as you go.

All eight sound keys open the same list. To undo your edits to a sound, load its preset again.

> If the folder is missing after installation, give the Field a few seconds to save the presets. Turn it off and back on.

## Play with the sound on T1

Press `T1`. The large labels show what each knob does right now. Try **19 Particles**.

- `blue` **Model** changes the sound and keeps your other knob settings.
- `ochre` **Spread** sets how far apart the drops are in pitch.
- `grey` **Density** sets how often you hear a drop.
- `orange` **Space / Q** adds echoes below 50. Above 50 each drop rings longer.

If you know Plaits, ochre is Harmonics, grey is Timbre and orange is Morph. Their names on the Field change with the model.

To keep the envelope, effects and volume of another synth, press `shift` + `T1` and choose **twine24**. To start with the original settings instead, load a numbered preset.

## Hold Shift on T1

![The Shift screen with AUX mix 0, Width 0, Tune 0 and Level 95](pictures/shift.png)

Hold `shift` and watch the labels change. These four controls work the same way on every model. Let go to return to the sound controls.

- `blue` **AUX mix** blends the main sound (OUT) with a second sound (AUX). With Width at 0, turn blue from 0 to 100 to go from OUT to AUX.
- `ochre` **Width** sets how far apart the two sounds sit in stereo. At 0, you hear the same blend in both ears. At 100, OUT goes left and AUX goes right.
- `grey` **Tune** moves the sound up or down one semitone per step. At 0, middle C stays middle C. At +12, it plays an octave higher.
- `orange` **Level** sets how loud Twine24 plays. If the whole preset is quiet, check the main volume, then hold Shift on T2 and turn orange to raise Volume.

Try **20 Inharmonic string** with Width at 0. Play a note with AUX mix at 0, then again at 100. The first time you hear the string ring. The second time you hear just the pluck.

## How to use the examples

Load the numbered preset to start with ochre, grey and orange at 50. The three numbers in each example are the settings to try on T1 with Shift released. C4 is middle C. C3 is the C one octave below it.

To hear the sound described under **AUX**, hold Shift and set Width to 0 and AUX mix to 100. Turn AUX mix back to 0 for the main sound.

"""
titles = [
    "Filter, distortion and FM",
    "Keys, pads and terrain",
    "Strings, steps and detune",
    "Waveshaping, FM and vowels",
    "Harmonics, wavetables and chords",
    "Speech, swarms and noise",
    "Particles, plucked strings and bells",
    "Kick, snare and hats",
]
for j, title in enumerate(titles):
    group = models[j * 3 : j * 3 + 3]
    span = group[0]["n"] + "-" + group[-1]["n"]
    s += f"## {span} / {title}\n\n![{', '.join(d['name'] for d in group)}](pictures/{span}.png)\n\n"
    for d in group:
        s += "### " + d["n"] + " " + d["name"] + "\n\n" + d["sound"] + "\n\n"
        # The installer groups all the knobs in a separate column.
        # Keep each model's name next to its controls on narrow screens too.
        s += f"- `blue` **{d['n']} {d['name']}**\n"
        for col, label, desc in zip(
            ["ochre", "grey", "orange"], d["labels"], d["knobs"]
        ):
            s += f"- `{col}` **{label}** {desc[0].lower()}{desc[1:]}\n"
        positions = " · ".join(
            f"{colour} {value}"
            for colour, value in zip(["Ochre", "Grey", "Orange"], d["target"])
        )
        s += f"\n**AUX** · {d['aux']}.\n\n"
        s += f"> **{d['note']} · {positions}**\n\n{d['listen']}\n\n"
s += """## Reading the screen

![Six operator B with the E.PIANO 1 patch selected](pictures/fm.png)

On **03, 04 and 05**, the name at the top right tells you which of the 32 FM sounds you’ve selected. Turn ochre to choose one, then play a new note to hear it. On these three models OUT and AUX sound the same.

![Particles with v12 LOG in the top left corner](pictures/logged.png)

The small text at the top left is only useful if you want to send a test report. Let go of Shift to see it.

- **v12** means you haven’t played this model yet.
- **v12 ...** means the Field is still waiting for the latest reading.
- **v12 LOG** means Twine24 has sent the reading to the Field. Give it a few seconds to save.

**1V PK** on Particles and Snare shows the most processing time one voice has used since you switched on. You can ignore this number while playing.

## Sound and preset problems

**No sound when browsing?** Turn the main volume up a little and tap a piano key. Turning ochre alone moves through the list in silence.

**Only a click on 20 or 21?** Hold Shift on T1 and set both AUX mix and Width to 0. Play the note again and hold the key down. If the note stops as soon as you let go, increase Release on T2.

**No presets after a restart?** Look for Twine24 under Shift + T1. If it’s there, check how many user preset slots are free. Open Field normally needs 44. It fills 24 and leaves 20 free. It also skips a twine24 folder you made yourself.

**No room?** Check the available pack memory in the installer. Preset slots and pack memory are counted separately.

## Tell me what you heard

[Send a short note](https://github.com/klaut/twine24/issues/new/choose) with the model number, what you played and what you heard. A sentence or two is enough.

To include a timing report, let the last note fade and keep the Field on. Disconnect the installer tab but leave the USB cable in place. Open [Twine24-Report.html](https://github.com/klaut/twine24/releases/download/v12-beta/Twine24-Report.html) in Chrome, click **Read OP-1 & save report** and allow MIDI access if asked.

Check **twine24-v12-results.txt** before you share it. Keep the original device logs private.

## Credits

Twine24 by klaut is based on Emilie Gillet’s [Plaits code](https://github.com/pichenettes/eurorack/tree/f4cfa7697095a28d292bff758beb51deb49b5a86/plaits). The Field handles the keyboard, envelope, effects and modulation, so some sounds will differ from the module. [Source and credits](https://github.com/klaut/twine24)
"""
(ROOT / "manual.md").write_text(s)
