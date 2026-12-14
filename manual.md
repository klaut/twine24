# twine24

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

## 01-03 / Filter, distortion and FM

![Filtered analog, Phase distortion, Six operator A](pictures/01-03.png)

### 01 Filtered analog

A bass or lead with a filter you can play by hand.

- `ochre` **Resonance** gives the filter a more pronounced whistle.
- `grey` **Cutoff** lets more treble through as you turn it up.
- `orange` **Shape** changes the wave and mixes in a lower octave.

**AUX at 100** · The high, thin part of the sound.

> **C3 · Ochre 68 · Grey 76 · Orange 50**
>
> Hold a low C. Set Resonance to 68. Slowly turn the grey knob from 20 up to 76. Listen for a high note that rises above the bass as the filter opens.

### 02 Phase distortion

A smooth note that can take on a glassy edge.

- `ochre` **Ratio** tunes one oscillator against the other.
- `grey` **Index** adds overtones as you turn it up.
- `orange` **Skew** shifts where the bend in the wave happens.

**AUX at 100** · A version without oscillator sync.

> **C4 · Ochre 50 · Grey 83 · Orange 28**
>
> Hold middle C and turn Index up to 83. Leave it there and turn Skew down to 28. Which setting gives the note a sharper edge?

### 03 Six operator A

A collection of FM basses and synth leads.

- `ochre` **Patch** chooses the sound for the next key you play.
- `grey` **Bright** brings out the high notes in the sound.
- `orange` **Speed** changes how quickly the sound develops.

**AUX at 100** · The same sound as the main output.

> **C3 · Ochre 0 · Grey 62 · Orange 50**
>
> At Patch 50, play a low C with CS 80. Turn ochre all the way down to select SOLID BASS and play it again. Try Bright at 62 to bring out the start of each note.

## 04-06 / Keys, pads and terrain

![Six operator B, Six operator C, Wave terrain](pictures/04-06.png)

### 04 Six operator B

Electric pianos, bells, plucked strings and percussion.

- `ochre` **Patch** chooses the sound for the next key you play.
- `grey` **Bright** brings out the bite at the start of the note.
- `orange` **Speed** changes how quickly the sound develops.

**AUX at 100** · The same sound as the main output.

> **C4 · Ochre 0 · Grey 50 · Orange 50**
>
> Play middle C at Patch 50 (XYLOPHONE). Turn ochre down to 0 (E.PIANO 1) and play the same key again. Hold it for a second. Which sound dies away first?

### 05 Six operator C

Organs, soft pads, strings and brass.

- `ochre` **Patch** chooses the sound for the next key you play.
- `grey` **Bright** adds or softens the top end.
- `orange` **Speed** changes how quickly the sound develops.

**AUX at 100** · The same sound as the main output.

> **C4 · Ochre 28 · Grey 58 · Orange 50**
>
> Turn Patch to 28 and check that the screen says SOUNDTRACK. Set Bright to 58. Play middle C, then add the G above it. Hold both keys and listen to the sound change.

### 06 Wave terrain

A tone that changes as you trace a path across a surface.

- `ochre` **Terrain** chooses the surface that makes the sound.
- `grey` **Radius** changes the size of the circle you trace.
- `orange` **Offset** moves the circle across the surface.

**AUX at 100** · A second tone from the same path.

> **C3 · Ochre 50 · Grey 82 · Orange 25**
>
> Hold a low C. With Radius at 82, turn Offset slowly down to 25. Find a spot where a small movement of the orange knob makes a big change in the sound.

## 07-09 / Strings, steps and detune

![String machine, Chiptune, Virtual analog](pictures/07-09.png)

### 07 String machine

A string section you can play with one finger.

- `ochre` **Chord** picks the chord that plays under each key.
- `grey` **Tone+FX** changes the tone and how the strings blend.
- `orange` **Register** changes which octaves stand out.

**AUX at 100** · The other side of the stereo string section.

> **C3 · Ochre 50 · Grey 78 · Orange 72**
>
> Set Tone+FX to 78 and Register to 72. Play a low note. With headphones on, hold Shift and turn ochre from 0 to 100. Listen to the strings spread out across your ears.

### 08 Chiptune

Tap one key to step through the notes of a chord.

- `ochre` **Chord** picks the notes in the chord.
- `grey` **Pattern** sets the order of the notes and the octave range.
- `orange` **Wave** changes the edge of the lead sound.

**AUX at 100** · A triangle wave playing the bass part.

> **C4 · Ochre 65 · Grey 23 · Orange 83**
>
> Set T2 to mono so each tap advances the same pattern. Try Chord 65, Pattern 23 and Wave 83. Tap middle C four times, keeping a steady beat. Listen to the order of the notes.

### 09 Virtual analog

Two tones that pulse against each other.

- `ochre` **Detune** tunes the two tones closer together or further apart.
- `grey` **Pulse** changes the pulse width, then adds a sharper buzz.
- `orange` **Saw** changes the shape of the second wave.

**AUX at 100** · A thinner tone made by subtracting the two waves.

> **C3 · Ochre 57 · Grey 36 · Orange 81**
>
> Hold a low C. Start with Detune at 50, then ease it up to 57. Listen to the pulse speed up. Set Pulse to 36 and Saw to 81 to hear it with a brighter edge.

## 10-12 / Folds, FM and vowels

![Waveshaping, Two operator FM, Granular formants](pictures/10-12.png)

### 10 Waveshaping

Start with a simple tone and turn it into a buzz.

- `ochre` **Shaper** chooses how to reshape the wave.
- `grey` **Fold** adds more overtones as you turn it up.
- `orange` **Asymmetry** changes one half of the wave more than the other.

**AUX at 100** · A different version of the folded wave.

> **C3 · Ochre 50 · Grey 82 · Orange 66**
>
> Turn Fold down to 10. Hold a low note and slowly turn Fold up to 82. When the buzz gets strong, try Asymmetry at 66. Listen for the change in the tone underneath.

### 11 Two operator FM

FM sounds ranging from hollow bass to metallic bells.

- `ochre` **Ratio** tunes one oscillator relative to the other.
- `grey` **Index** controls how strongly one changes the other.
- `orange` **Feedback** feeds sound back in to change the texture.

**AUX at 100** · A lower tone you can mix under the main sound.

> **C4 · Ochre 33 · Grey 77 · Orange 50**
>
> Play a short tune. Set Ratio to 33 and Index to 77, then play it again. Listen for the bell sound above the tune. Hold Shift and turn blue up a little to add a lower voice.

### 12 Granular formants

A note that can sound like a changing vowel.

- `ochre` **Ratio** sets the distance between two peaks in the sound.
- `grey` **Formant** moves the peaks together, changing the vowel.
- `orange` **Shape** changes the shape of each tiny burst of sound.

**AUX at 100** · A second tone in sync with the note.

> **C3 · Ochre 50 · Grey 76 · Orange 35**
>
> Hold a low C. Set Shape to 35, then slide Formant slowly from 25 to 76. Listen for the change you hear when you sing the same note and move from “oo” to “ah”.

## 13-15 / Partials, tables and chords

![Additive, Wavetable, Chords](pictures/13-15.png)

### 13 Additive

One note built from many pitches sounding together.

- `ochre` **Bumps** changes how many groups of overtones stand out.
- `grey` **Centroid** moves the emphasis from low overtones to high ones.
- `orange` **Slope** changes how many nearby overtones you hear.

**AUX at 100** · An organ sound.

> **C3 · Ochre 32 · Grey 75 · Orange 68**
>
> Set Bumps to 32 and Slope to 68. Hold a low C and slowly raise Centroid to 75. See if you can pick out a higher note moving above the bass.

### 14 Wavetable

A grid of sounds you can move through with two knobs.

- `ochre` **Bank** chooses a bank of waves and how they blend.
- `grey` **Row** moves up and down the grid.
- `orange` **Column** moves across the grid.

**AUX at 100** · A grainier, low-resolution version of the same wave.

> **C4 · Ochre 50 · Grey 18 · Orange 86**
>
> Set Row to 18. Hold middle C and turn Column up to 86. Now hold Shift and set AUX mix to 100. Let go of Shift and repeat the sweep. Listen for the grainier edge on the same sounds.

### 15 Chords

Play a whole chord with one key.

- `ochre` **Chord** chooses the type of chord.
- `grey` **Inversion** moves individual notes up or down an octave.
- `orange` **Wave** changes the tone from organ to synth.

**AUX at 100** · The root note of the chord.

> **C3 · Ochre 67 · Grey 66 · Orange 25**
>
> Set Chord to 67 and Wave to 25. Hold one key and turn Inversion up to 66. Listen for individual notes changing octave. To hear the root on its own, hold Shift and turn blue to 100.

## 16-18 / Speech, swarms and noise

![Speech, Swarm, Filtered noise](pictures/16-18.png)

### 16 Speech

A singing or speaking voice you can play in tune.

- `ochre` **Voice** chooses a type of voice or a set of words.
- `grey` **Register** makes the voice sound larger or smaller.
- `orange` **Sound** picks the vowel or word.

**AUX at 100** · The buzz or breath behind the voice.

> **C3 · Ochre 88 · Grey 40 · Orange 64**
>
> Try Voice 88, Register 40 and Sound 64. Tap a low C. Turn orange a few steps and tap again to hear another word. Keep the word and change Register to hear a different voice.

### 17 Swarm

A crowd of short notes that can merge into a single tone.

- `ochre` **Spread** spreads the notes further apart in pitch.
- `grey` **Density** sets how often a new note starts.
- `orange` **Length** sets how long the notes overlap.

**AUX at 100** · The same pitches played with smoother tones.

> **C4 · Ochre 21 · Grey 70 · Orange 83**
>
> Set Spread to 21 and Density to 70. Hold middle C and turn Length slowly from 10 to 83. Listen for the point where the gaps between the notes disappear.

### 18 Filtered noise

A hiss you can play a tune with.

- `ochre` **Mode** chooses which part of the hiss comes through.
- `grey` **Clock** changes the hiss from grainy to smooth.
- `orange` **Resonance** brings out the pitch of the key you play.

**AUX at 100** · Two narrow bands of noise.

> **C4 · Ochre 50 · Grey 28 · Orange 79**
>
> Leave Mode at 50. Turn Clock down to 28 and Resonance up to 79. Play middle C, then the G above it. Can you hear the two notes inside the hiss?

## 19-21 / Impacts, strings and resonators

![Particles, Inharmonic string, Modal resonator](pictures/19-21.png)

### 19 Particles

Drops of sound that scatter and ring like rain.

- `ochre` **Spread** sets how far apart the drops are in pitch.
- `grey` **Density** sets how often you hear a drop.
- `orange` **Space / Q** adds echoes below 50 and a stronger ring above 50.

**AUX at 100** · The dry clicks that start each drop.

> **C4 · Ochre 64 · Grey 34 · Orange 16**
>
> Hold middle C. Set Spread to 64 and thin out the drops with Density at 34. Turn Space / Q down to 16. Listen to the echoes between drops. Now take it up to 80 and hear how each drop rings.

### 20 Inharmonic string

A plucked string with a sound that can turn metallic.

- `ochre` **Material** makes the overtones sound more or less metallic.
- `grey` **Bright** changes how sharply you pluck the string.
- `orange` **Decay** sets how long the string rings.

**AUX at 100** · The pluck on its own.

> **C3 · Ochre 76 · Grey 68 · Orange 82**
>
> Play a low C. Now set Material to 76, Bright to 68 and Decay to 82. Play the same note again and hold it. Listen for the metallic notes that hang in the air after the pluck.

### 21 Modal resonator

A single strike that can ring like a bell.

- `ochre` **Structure** changes the pitches that ring together.
- `grey` **Bright** makes the initial strike softer or brighter.
- `orange` **Decay** sets how long the sound rings after the strike.

**AUX at 100** · The strike on its own.

> **C4 · Ochre 38 · Grey 65 · Orange 88**
>
> Leave AUX mix and Width at 0. Set Structure to 38 and Bright to 65. Play middle C with Decay at 15, then play it again at 88. Hold the key both times so you can hear how long it rings.

## 22-24 / Kick, snare and hats

![Bass drum, Snare drum, Hi-hat](pictures/22-24.png)

### 22 Bass drum

A kick drum with a click at the front and a low note underneath.

- `ochre` **Hit+Drive** adds punch, then distortion.
- `grey` **Tone** changes the tone of the drum.
- `orange` **Decay** sets how long the bass note lasts.

**AUX at 100** · A second kick drum sound.

> **C2 · Ochre 75 · Grey 38 · Orange 67**
>
> Play a low C once per beat. Turn Hit+Drive up to 75 and Tone down to 38. Bring Decay up to 67. Can you hear the bass note carrying over into the next beat?

### 23 Snare drum

A snare with a solid knock and a rattle of wires.

- `ochre` **Snappy** blends the sound of the shell with the wires.
- `grey` **Tone** changes the tone of the shell.
- `orange` **Decay** sets how long the snare rattles.

**AUX at 100** · A second snare sound.

> **C3 · Ochre 78 · Grey 57 · Orange 32**
>
> Play on beats two and four. Set Tone to 57 and Decay to 32. Turn Snappy up to 78 to hear the wires. Turn it back down and listen for the knock of the drum underneath.

### 24 Hi-hat

A short metallic tick or a long, open hi-hat.

- `ochre` **Noise** blends the metallic sound with noise.
- `grey` **Cutoff** cuts the low end as you turn it up.
- `orange` **Decay** sets how long the hiss lasts.

**AUX at 100** · A different metallic hi-hat sound.

> **C4 · Ochre 68 · Grey 63 · Orange 84**
>
> Set Noise to 68 and Cutoff to 63. Tap four even notes with Decay at 15, then repeat at 84. Listen for the hiss from one hit spilling into the next.

## What do the little numbers mean?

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
