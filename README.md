<p align="center"><img src="pictures/twine24.png" width="174" alt="Four interwoven waves in the Field encoder colours"></p>

# twine24

**24 synthesis models for OP-1 Field** · Six voices · Stereo · Open Field 0.50 · Community beta v12

Play a chord with one finger, turn a pluck into a ringing string, or build a shower of tiny pitched impacts. Twine24 adapts Emilie Gillet’s Plaits synthesis models to the Field keyboard. Choose a model with blue and use the three controls next to it to shape the sound.

[**Get the complete beta**](https://github.com/klaut/twine24/releases/download/v12-beta/Twine24-v12-beta.zip) · [Download just the pack](https://github.com/klaut/twine24/raw/main/twine24.pack) · [Read the manual](manual.md) · [Report a finding](https://github.com/klaut/twine24/issues/new/choose)

| T1 · Particles | Hold Shift |
|---|---|
| ![Particles, with its three controls](pictures/playing.png) | ![Output controls on a fresh Particles preset](pictures/shift.png) |

## Hear it before you install

Download the [sound guide](https://github.com/klaut/twine24/releases/download/v12-beta/Twine24-Sounds.html) and open the file in a browser. Select a model and compare **Play preset** with **Play variation**. Use the left and right arrow keys to move between models. The guide works offline. It needs no MIDI access.

The [32-page player’s guide](Twine24.pdf) includes a clickable model index, both knob pages for every sound, and 24 listening exercises. Displays are desktop renders of the pack’s T1 area. The listening examples use the same synthesis code with a short fade. The hardware adds its own mixer, envelopes, modulation and effects.

## Install on an existing Open Field setup

1. Check for OP-1 Field OS **1.7.3** and **Open Field 0.50**. This is a third-party beta. Back up important work and only install packs you trust. Read the [Open Field guide](https://github.com/LaP0573/open-field/blob/main/docs/guide.md) if you need the prerequisites.
2. Unzip the download. Connect on the [Open Field page](https://lap0573.github.io/open-field/). In Packs, use **+** and choose only `twine24.pack`. Check pending changes, send, confirm with **T1** on the Field and wait for verification. Update earlier builds in place.
3. Let the Field finish starting. Give it a few seconds to write the sounds, then turn it off and on once more.
4. In Synth, press **Shift + a spare slot key (1 to 8)**. Release Shift. Choose **twine24** with blue and **09 virtual analog** with ochre. Start with your listening volume low and play a note.

All eight slots can browse the 24 sounds. **Shift + T1** chooses the engine directly. It keeps the slot’s envelope, effects and volume. Press **Shift** on T1 for AUX mix, Width, Tune and Level. For patch Volume, use **Shift + orange on T2**.

The standard space check needs 44 free user preset slots to write a new bank. It uses 24 and keeps 20 free. A custom preset limit can change this. Open Field preserves existing files, including an older `open` preset, and skips a user-created folder of the same name. If needed, hold **Help** while powering on until the startup screen appears to skip packs once. Remove Twine24 through the installer. Its presets can remain on disk.

## What to expect

This is an independent fixed-point adaptation. The three sound controls follow Harmonics, Timbre and Morph. The 24 numbered presets start at noon with Tune 0, main OUT, no FX and no LFO. The original panel shares knob positions across models. The bank gives each one the same starting point. The three six-operator banks offer 32 patches each.

Trigger timing, filters, random textures, speech, drum tails and low-pass gate behaviour can differ from the module. The Field supplies T2 and keyboard articulation. Custom module data, CV inputs and unpatched free-running behaviour are outside this version.

**Testing is open.** The 24 presets passed desktop rendering checks. A prior v11 session on a Field sounded clean on models 09 to 22. That session did not cover every setting or establish headroom with effects. The public v12 build still needs wider hardware testing. [Testing notes and report instructions](TESTING.md)

## For contributors

[Build and verify](BUILD.md) · [Catalog entry for review](docs/twine24.json) · [Release notes](changes.json) · [MIT license](LICENSE) · [Third-party notices](NOTICES.md)

Twine24 by [klaut](https://github.com/klaut) uses [Plaits](https://github.com/pichenettes/eurorack/tree/f4cfa7697095a28d292bff758beb51deb49b5a86/plaits), [stmlib](https://github.com/pichenettes/stmlib) and the [Open Field](https://github.com/LaP0573/open-field) pack interface. This community project is unaffiliated with the original instrument makers. The repository contains no stock firmware. The single catalog entry is a proposal. Listing is subject to Open Field review.
