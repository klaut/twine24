# Try the beta

A short listening report is useful. Play at a comfortable volume and choose the sounds you are curious about. There is no need to stress the instrument or recreate a crash.

## One session

- Pick a numbered sound from **Synth → Shift + 1 to 8 → twine24**. Try 01 to 08, 23 or 24 if you want to cover gaps in earlier testing. Check the name, level and pitch against a familiar sound.
- Hold Shift on T1. Check that the four large controls become AUX mix, Width, Tune and Level. At Tune 0, each preset passes the keyboard pitch to the model. Chords, percussion and noise have their own pitch behaviour.
- On 21, leave AUX mix and Width at zero. Play a fresh key with Decay at 15, then at 88. Hold it long enough to hear the ring. Give the Field envelope enough sustain.
- Play your usual chords or patterns. If you add effects, mention which ones. If you hear a click, a dropout or a sudden loss of sound, stop and note what you heard.

## One optional report

Leave the Field on. Release the keys and let the tails fade. Wait about five seconds. T1 shows **v12 LOG** after the current timing reaches the logger. If the unit shows a warning and still responds, collect before restarting.

1. Disconnect the installer tab. Open the downloaded **Twine24-Report.html** in desktop Chrome with the Field connected in play mode.
2. Select **Read OP-1 & save report** and allow MIDI and SysEx. Alternatively, use **save logs** in Open Field and drop the original ZIP into the reader locally. If a summary is incomplete, wait a minute and try again without replaying.
3. Review the text summary. The offline reader keeps model timings, control settings and relevant warnings. It does not upload anything. Keep the original ZIP, raw logs and device identifiers private.
4. [Share a finding](https://github.com/klaut/twine24/issues/new/choose). Mention what you heard even if the numbers look fine.

The reader cannot measure audible quality, T2 Volume or whole-device headroom. A six-voice reading can include voices still ringing after release. Individual peaks and combined peaks can occur at different times.

## Evidence for this version

- On the desktop, all 24 embedded presets were decoded from the built pack, checked for neutral tuning and rendered at C1, C4 and A4. Tests also covered 96 FM patches, 144,000 changing blocks, simultaneous voices, release tails, screen bounds and report parsing. USB tests used a simulated device.
- At matching controls, the v12 synthesis output matched the v11 desktop baseline across 123,904 stereo blocks. Blackfin simulator results matched the v11 timing runs. A simulator cannot predict the remaining real-time audio budget of a loaded Field.
- On hardware, **v8** previously switched off under load on Particles and Snare. Later versions changed the implementation. In **v11**, models 09 through 22 were heard cleanly in a session with 905 note starts. Twelve models reached six voices, including release tails. The report had no shutdown warning. The largest combined synthesis reading was 233,555 cycles on model 20. One session cannot certify every model or configuration.
- **v12** carries the same synthesis code with new preset defaults. Please help confirm preset installation, loudness, live control response, polyphony and use with effects. No final stability claim is made.
