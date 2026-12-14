"""Build the Open Field panel manual from the same text as the listening guide."""

from guide_data import ROOT, models

s = """# twine24

Twine24 is a port of Mutable Instruments’ Plaits for the OP-1 Field. Each of the 24 models has its own preset. You can play up to six notes at once.

If you’re wondering where to start, try **19 Particles**. Hold a note and turn the grey knob down until you can hear individual drops. Now turn orange to the left. You’ll hear the drops echo into the spaces between them.

![The three knobs on Particles set to Spread 64, Density 34 and Space / Q 16](pictures/playing.png)

[Find the matching Plaits model](https://github.com/klaut/twine24#plaits-to-twine24) · [Download the beta](https://github.com/klaut/twine24/releases/tag/v12-beta)

## How to find a sound

`shift` + `1-8`

1. Press **Synth**. Hold `shift` and press one of the eight numbered sound keys. Pick a slot you’re happy to change.
2. Let go of `shift`. Turn `blue` until you see **twine24**.
3. Turn `ochre` to choose a preset. Tap a piano key to hear it. Try **09 virtual analog** for a familiar starting sound.

All eight keys open the same list. Each key holds one sound at a time. Load a preset again to get back to its original settings.

> If the folder is missing just after installation, give the Field a few seconds to save the presets. Then turn it off and back on.

## What do the knobs do?

On T1 the big labels tell you what each knob does. Ochre, grey and orange follow Harmonics, Timbre and Morph on Plaits. Here’s how they work on **19 Particles**.

- `blue` **Model** picks a different sound but leaves the other knobs where you set them.
- `ochre` **Spread** sets how far apart the drops are in pitch.
- `grey` **Density** sets how often you hear a drop.
- `orange` **Space / Q** adds echoes to the left of 50. Turn right of 50 and the drops ring out at a clearer pitch.

Want to keep the envelope, effects and LFO from a sound you already like? Press `shift` + `T1` and choose **twine24** there.

## Hold Shift on T1

![Hold Shift to see AUX mix, Width, Tune and Level](pictures/shift.png)

Most models make two sounds at once. OUT is the main sound and AUX is an alternative. On a plucked string, for instance, OUT is the ringing string and AUX is the pluck itself.

- `blue` **AUX mix** lets you hear OUT at 0, AUX at 100, or a blend in between.
- `ochre` **Width** sends that blend to both ears at 0. At 100, OUT goes left and AUX goes right.
- `grey` **Tune** moves the sound up or down in semitones. Leave it at 0 to play in the same key as the other synths.
- `orange` **Level** adjusts the volume of the synth. If the whole preset sounds quiet, check the main volume knob, then hold Shift on T2 and turn orange.

Release Shift to get back to the sound controls. Each preset starts with all three sound knobs at 50. The examples below give you a note to play and three settings to try, in order from ochre to grey to orange.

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
            s += f"- `{col}` **{label}** {desc[0].lower()}{desc[1:]}\n"
        positions = " · ".join(
            f"{colour} {value}"
            for colour, value in zip(["Ochre", "Grey", "Orange"], d["target"])
        )
        s += f"\n**AUX at 100** · {d['aux']}.\n\n"
        s += f"> **{d['note']} · {positions}**\n>\n> {d['listen']}\n\n"
s += """## What do the little numbers mean?

![Particles after playing, with an example timing reading](pictures/logged.png)

You can ignore these while you play. They’re useful if you want to send a test report. Let go of Shift and look at the top left of T1.

- **v12** means Twine24 hasn’t measured this model yet.
- **v12 ...** means the latest reading is still waiting to be saved.
- **v12 LOG** means Twine24 has sent its latest reading to the Field’s log. Give it a few seconds to save.

On Particles and Snare, **1V PK** shows the most work the processor has done for one voice in a single block of sound since you switched on. A high number alone doesn’t tell you whether the audio broke up. The numbers in these pictures are examples.

## If something goes wrong

![The message you see when the Field switches the engine off](pictures/off.png)

**No sound?** Turn the main volume up a little and play a new note. On 20 Inharmonic string or 21 Modal resonator, set AUX mix and Width to 0 if all you hear is a click.

**Switched off?** If the Field still responds, you can save a report before restarting. To start once with all packs off, hold `help` as you switch on and keep holding until the startup screen appears.

**No room?** Check the memory available for packs on the Open Field page.

**Engine there but no presets?** Check your sound library. Open Field normally needs 44 free preset slots. It fills 24 and leaves 20 spare. A pack that changes the preset limit may change this rule. Open Field leaves existing presets alone and skips a twine24 folder you made yourself. Removing the pack can leave the sounds on disk.

## Tell me what you heard

[Send a few words about your session](https://github.com/klaut/twine24/issues/new/choose). Which model were you playing? Were you holding a chord, turning a knob or using an effect? What did you hear? That’s enough to get started.

If you’d like to include a timing report, keep the Field on and let the last note fade. Disconnect the installer page. Open [Twine24-Report.html](https://github.com/klaut/twine24/releases/download/v12-beta/Twine24-Report.html) in Chrome. Check that the top right says **v10–v12**. Older readers can miss v12 readings. Connect the Field by USB in play mode and click **Read OP-1 & save report**. Allow MIDI and SysEx if Chrome asks.

Already saved the logs? Drop the ZIP onto the reader. Check the text file before sharing it. Keep the original device logs private.

## Credits

Twine24 by klaut is based on Emilie Gillet’s [Plaits code](https://github.com/pichenettes/eurorack/tree/f4cfa7697095a28d292bff758beb51deb49b5a86/plaits). The Field handles the keyboard, envelope, effects and modulation, so some sounds will differ from the module. [Source and credits](https://github.com/klaut/twine24)
"""
(ROOT / "manual.md").write_text(s)
