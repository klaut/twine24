# Try Twine24 v15 on your Field

Pick a sound you like and play the way you normally do. [Tell me what you heard](https://github.com/klaut/twine24/issues/new/choose). The model number and a few words about what you played are enough. No need to try every sound or send a report.

## A few things to listen for

- On **09 Virtual Analog**, let a chord ring out. Try it again with AUX mix and Width halfway up. How does it sound with your usual sequencer or effect?
- Let go of the keys and turn blue to **03**, **04** or **05** while the chord fades. Listen for a fresh attack. You should only hear one when you play another note.
- Load a preset with **Synth → Shift + 1–8**. Let go of Shift, choose **twine24** with blue and a preset with ochre. Tap a piano key. How does the volume compare with your usual synth?
- Try a chord with your favourite effect. Do the notes ring out cleanly? Mention the effect and the model number if you hear a click or a gap.
- On **23 Snare drum**, turn orange up for a long decay. Play a few notes close together. As the last one rings, hold **Shift** and turn **blue** up from zero. Listen for the second drum blending in smoothly.
- If you play a Plaits, I’d love to know which knobs or sounds feel different. The [model map](https://github.com/klaut/twine24#plaits-to-twine24) will help you find the same sound.

If the sound cuts out, there’s no need to make it happen again. If the Field still responds, leave it on while you save a report.

## Save a report if you like

1. Let the last note fade. Release Shift on T1 and look for **v15 LOG** in the top left. Give the Field about five seconds to save. If it shows a warning instead, go straight to the next step.
2. Keep the Field connected by USB in play mode. Click **disconnect** in the Open Field installer.
3. Download [Twine24-Report.html](https://github.com/klaut/twine24/releases/download/v15-beta/Twine24-Report.html) or use the copy from the v15 ZIP. Open it in desktop Chrome. Check for **v10–v15** in the top right.
4. Click **Read OP-1 & save report**. Allow MIDI and SysEx access if asked. It can take about a minute if the Field just started a new log file.

If you already saved a ZIP with Open Field’s **save logs** button, drop it onto the reader. If it shows an older session or a model is missing, try the USB button while the Field is still on. You don’t need to play again.

The reader saves **twine24-v15-results.txt** on your computer. If it finds only a shutdown warning, it saves **twine24-shutdown.txt** instead. Nothing is uploaded. Read the file before sharing any lines from it. Keep the original ZIP and device logs private.

## What the numbers mean

The voice count includes notes still ringing after you release the keys. The busiest moment for a single voice and the busiest moment for a whole chord can happen at different times. The readings cover Twine24’s synthesis only. They can’t tell us how much room is left for effects, how loud a preset was or whether you heard a click.

## What we’ve tested

We compared v15 with v14 in the Blackfin simulator. The 24-model comparison matched sample for sample across 1,523,712 stereo frames. Four more tests on **09 Virtual Analog** matched for another 294,912 frames. With six voices playing the preset, peak processing time fell from 133,289 to 100,494 cycles. That measures Twine24 alone. Your kit, effects and other sounds also use the Field’s processor.

We tested all three FM banks with simulated key releases, model changes and new key presses. We also checked the pack with the Open Field 0.50 and 0.51 installers. We’d like to hear how v15 plays on your Field.

### Earlier hardware tests


On an OP-1 Field running OS 1.7.3 and Open Field 0.50, **v14 Snare** played 354 notes and reached six voices. The player heard clean audio through the chords and the AUX sweep. The report showed no shutdown warning. Earlier builds could switch off during overlapping Snare notes. This is one successful session, with that particular setup.

The [Snare tests](https://github.com/klaut/twine24/blob/v14-beta/tests/SNARE.md) show the largest CPU saving when AUX mix and Width are both at zero. Turning either up brings the second drum back in. The tests measure the synth on its own.

Earlier hardware sessions covered models 01–13 in v12 and 09–22 in v11. On the computer, we tested all 24 v14 presets at C1, C4 and A4, all 96 FM patches, six overlapping voices and 144,000 blocks with changing controls.
