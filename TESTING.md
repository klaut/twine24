# Try Twine24 v18 on your Field

Pick a sound you like and play the way you normally do. [Tell me what you heard](https://github.com/klaut/twine24/issues/new/choose). The model number and a few words about what you played are enough. No need to try every sound or send a report.

## Display

Visual is the default. To compare it with Classic, open **SYS → PACKS**, select **twine24** with ochre and click it. Turn orange to change Display. Check T1 and Shift on the same model in both views.

## Three synth slots

On Open Field 0.54, use **Twine24 v18** and **Dice v21 beta**. Load a different Twine24 preset in each of three spare Synth slots. Select the first slot again. In Dice, press **Shift + T4** and release Shift. Set Main to **current**, Pulse to the second slot and Answer to the third. Give each row a level above zero. Start with short releases and effects off.

On T2, hold a key and click **grey** for HOLD. Check each row on Routing by clicking **ochre** to solo it. Click again to bring the others back. On T2, click grey with the keys up to stop.

## A few things to listen for

- On **09 Virtual Analog**, play a chord and release the keys. Hold Shift and turn blue to 50, then ochre to 50. Release Shift and play the chord again. How does it sound with your usual sequencer or effect?
- Let go of the keys and turn blue to **03**, **04** or **05** while the chord fades. Listen for a fresh attack. You should only hear one when you play another note.
- Load a preset with **Synth → Shift + 1–8**. Let go of Shift, choose **twine24** with blue and a preset with ochre. Tap a piano key. How does the volume compare with your usual synth?
- Try a chord with your favourite effect. Do the notes ring out cleanly? Mention the effect and the model number if you hear a click or a gap.
- On **23 Snare drum**, turn orange up for a long decay. Play a few notes close together. Lift your fingers, hold **Shift** and turn **blue** from 0 to 50. Release Shift and play again.
- If you play a Plaits, I’d love to know which knobs or sounds feel different. The [model map](https://github.com/klaut/twine24#plaits-to-twine24) will help you find the same sound.

If the sound cuts out, there’s no need to make it happen again. If the Field still responds, leave it on while you save a report.

## Save a report if you like

1. Let the last note fade. Release Shift on T1 and look for **v18 LOG** next to the model name. Give the Field about five seconds to save. If it shows a warning instead, go straight to the next step.
2. Keep the Field connected by USB in play mode. Click **disconnect** in the Open Field installer.
3. Open the [v18 report reader](Twine24-Report.html) in desktop Chrome. Check for **v10–v18** in the top right.
4. Click **Read OP-1 & save report**. Allow MIDI and SysEx access if asked. It can take about a minute if the Field just started a new log file.

If you already saved a ZIP with Open Field’s **save logs** button, drop it onto the reader. If it shows an older session or a model is missing, try the USB button while the Field is still on. You don’t need to play again.

The reader saves **twine24-v18-results.txt** on your computer. If it finds only a shutdown warning, it saves **twine24-shutdown.txt** instead. Nothing is uploaded. Read the file before sharing any lines from it. Keep the original ZIP and device logs private.

## What the numbers mean

The v18 report gives the highest combined time for all Twine24 slots in a single audio block. Each model has a separate breakdown. A model’s **6+** column groups blocks with six or more voices. The report also shows the exact maximum voice count for that model.

The voice count includes notes still ringing after you release the keys. The busiest moment for a single voice and the busiest moment for a whole chord can happen at different times. These cycle counts cover Twine24 alone.

If the log includes **Whole Field audio**, the report shows the last four-second average recorded by Open Field and the peak since startup or the last reset. Open Field sometimes skips a log entry. For a specific passage, reset the peaks in **PERFS** before you play and take a photo afterwards.

## What we’ve tested

On an OP-1 Field running Open Field 0.54, three slots played **01 Filtered analog**, **04 Six operator B** and **21 Modal resonator** with Dice v21 and Y controlling velocity. Twine24’s screen peak was 16% in Visual and 14% in Classic. The Field showed 84% peak sound load and 44.2 MB free in both photos.

The session reached 86.1% sound load. SMASH was active on the master. Dice displayed **High load** during rhythm changes. It can skip a new note on an extra slot when the Field is busy. Open Field recorded no pack shutdowns. For more headroom, shorten the piano’s release or bypass a master effect.

In v18, **20 Inharmonic string** rings longer than in v17. On both 20 and 21, turning orange clockwise reduces damping. The Damp number falls as the sustained note gets longer.

### Version 17

We compared v17 with v16 in the Blackfin simulator. All 24 models matched sample for sample across 1,523,712 stereo frames. Four tests on **09 Virtual analog** matched for another 294,912 frames.

With six voices playing and AUX and Width at zero, each block took 1,878 fewer cycles on 23 models and 1,512 fewer on Snare. The Virtual analog preset peaked at 98,616 cycles, down from 100,494. With AUX or Width turned up, the biggest change in the 24-model test was an increase of 155 cycles on Hi-hat, under 0.1%. These timings cover Twine24 alone.

In a desktop test we asked for a timing report before the last chord had been counted. The reader could get an earlier peak. This build waits until the count is ready. We also tested old reports from v10 through v16 and the warning that appears if Open Field switches off the pack. On the OP-1 Field, all seven models we tried reached six voices. The session included Virtual Analog, Particles and Snare. The report showed no shutdown warning.

### Earlier hardware tests

On an OP-1 Field running OS 1.7.3 and Open Field 0.50, **v14 Snare** played 354 notes and reached six voices. The player heard clean audio through the chords and the AUX sweep. The report showed no shutdown warning. Earlier builds could switch off during overlapping Snare notes. This is one successful session, with that particular setup.

The [Snare tests](https://github.com/klaut/twine24/blob/v14-beta/tests/SNARE.md) show the largest CPU saving when AUX mix and Width are both at zero. Turning either up brings the second drum back in. The tests measure the synth on its own.

Earlier hardware sessions covered models 01–13 in v12 and 09–22 in v11. On the computer, we tested all 24 v14 presets at C1, C4 and A4, all 96 FM patches, six overlapping voices and 144,000 blocks with changing controls.
