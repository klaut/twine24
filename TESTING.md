# Try Twine24 on your Field

Pick a sound you like and play the way you normally do. [Tell me what you heard](https://github.com/klaut/twine24/issues/new/choose). The model number and a few words about what you played are enough. If something cuts out, there’s no need to make it happen again.

## A few things to listen for

- Load a preset with **Synth → Shift + 1–8**. Release Shift, choose **twine24** with blue and a preset with ochre. Tap a piano key. How does the volume compare with your usual synth?
- On **21 Modal resonator**, leave AUX mix and Width at 0. Play a note with Decay at 15, then play it again at 88. Hold the key both times and listen for the longer ring. If the sound cuts off too soon, check the sustain on T2.
- Try a chord with a favourite effect. If you hear a click or the sound cuts out, mention the effect and what you were doing at the time.

## Save a report if you like

Let the last note fade, release Shift and look at the top left of T1. When you see **v12 LOG**, give the Field about five seconds to save. Leave it on. If it shows a warning and still responds, try to save the report before restarting.

Open [Twine24-Report.html](https://github.com/klaut/twine24/releases/download/v12-beta/Twine24-Report.html) in desktop Chrome. Look for **v10–v12** in the top right. If a message asks for “v10 LOG or v11 LOG”, you have the old reader. It ignores v12 readings. You can use the same session or saved ZIP in the new reader.

- **If you saved the logs already**, drop the original Open Field ZIP onto the reader. You can also click **Open saved logs** and choose the ZIP.
- **If the Field is connected by USB**, disconnect the installer tab and keep the Field in play mode. Click **Read OP-1 & save report**. Allow MIDI and SysEx if asked.

The reader saves **twine24-v12-results.txt** on your computer. If a model is missing, wait a minute and try again over USB without playing anything else. Twine24 repeats the readings while the Field stays on.

Read the text file before sharing it. It lists the models, peak processing times, knob settings and any warnings the reader recognised. Nothing is uploaded. Keep the original ZIP and device logs private.

## What the numbers mean

The report counts voices that are still ringing after you release the keys. Six voices can be a chord, several overlapping notes or both. The busiest moment for a single voice and the busiest moment for the whole chord can happen at different times.

The readings cover Twine24’s synthesis only. They can’t tell us how much room is left for effects, how loud the preset was or whether you heard a click.

## What we’ve tested

On an OP-1 Field, models **01–13** sounded clean in a v12 session. All 13 reached six voices, including notes fading out. An earlier v11 session covered **09–22** and also sounded clean. Neither report showed a shutdown warning. We still want to hear how the other models play in v12, especially **23 Snare drum** and **24 Hi-hat**.

- On the desktop, all 24 embedded presets were decoded from the built pack, checked for neutral tuning and rendered at C1, C4 and A4. Tests also covered 96 FM patches, 144,000 changing blocks, simultaneous voices, release tails, screen bounds and report parsing. USB tests used a simulated device.
- At matching controls, the v12 synthesis output matched the v11 desktop baseline across 123,904 stereo blocks. Blackfin simulator results matched the v11 timing runs. A simulator cannot predict the remaining real-time audio budget of a loaded Field.
- On v8, Particles and Snare could switch off under load. The code has changed since then. The v12 pack uses the same synthesis code as v11 and adds the numbered presets. More testing with different effects, settings and other packs will help us understand where the limits are.
