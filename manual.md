# twine24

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

## 01-03 / Filter, distortion and FM

![Filtered analog, Phase distortion, Six operator A](pictures/01-03.png)

### 01 Filtered analog

A bass or lead with a filter you can open as you play.

- `blue` **01 Filtered analog**
- `ochre` **Resonance** brings out a whistle as you move away from 50.
- `grey` **Cutoff** lets more treble through as you turn it up.
- `orange` **Shape** changes the wave and adds a low octave near either end.

**AUX** · A thinner sound with the bass filtered out.

> **C3 · Ochre 68 · Grey 76 · Orange 50**

Set Resonance to 68 and Cutoff to 20. Hold a low C and slowly turn grey up to 76. The whistle rises while the bass note stays put.

### 02 Phase distortion

A round tone that can take on a glassy edge.

- `blue` **02 Phase distortion**
- `ochre` **Ratio** tunes one oscillator against the other.
- `grey` **Index** adds brighter overtones as you turn it up.
- `orange` **Skew** bends the wave more sharply to one side.

**AUX** · A version with the two oscillators running freely.

> **C4 · Ochre 50 · Grey 83 · Orange 28**

Hold middle C and turn Index up to 83. Leave it there. Move Skew back and forth between 50 and 28 to hear the sharp edge of the note change.

### 03 Six operator A

A bank of 32 FM sounds for bass lines and leads.

- `blue` **03 Six operator A**
- `ochre` **Patch** selects a patch for the next note you play.
- `grey` **Bright** brings out the brighter overtones.
- `orange` **Speed** slows the attack and decay as you turn it up.

**AUX** · The same FM sound as OUT.

> **C3 · Ochre 0 · Grey 62 · Orange 50**

Play a bass line with the starting patch, CS 80. Turn ochre all the way down to SOLID BASS and play it again. Raise Bright to 62 to bring out the attack.

## 04-06 / Keys, pads and terrain

![Six operator B, Six operator C, Wave terrain](pictures/04-06.png)

### 04 Six operator B

Electric pianos, bells, plucked strings and percussion.

- `blue` **04 Six operator B**
- `ochre` **Patch** selects a patch for the next note you play.
- `grey` **Bright** adds bite to the start of the note.
- `orange` **Speed** slows the attack and decay as you turn it up.

**AUX** · The same FM sound as OUT.

> **C4 · Ochre 0 · Grey 50 · Orange 50**

Play middle C on XYLOPHONE. Turn ochre down to 0 for E.PIANO 1 and play the same key again. Hold it down to hear the bell sound fade into the piano tone.

### 05 Six operator C

Organs, soft pads, strings and brass.

- `blue` **05 Six operator C**
- `ochre` **Patch** selects a patch for the next note you play.
- `grey` **Bright** brightens the sound as you turn it up.
- `orange` **Speed** slows the attack and decay as you turn it up.

**AUX** · The same FM sound as OUT.

> **C4 · Ochre 28 · Grey 58 · Orange 50**

Turn Patch to 28 for SOUNDTRACK. Set Bright to 58. Play middle C and the G above it together. Now turn Speed down and play the pair again. Listen to how quickly the chord swells.

### 06 Wave terrain

A changing tone made by tracing a circle over a virtual landscape.

- `blue` **06 Wave terrain**
- `ochre` **Terrain** chooses the landscape the oscillator follows.
- `grey` **Radius** makes the circle larger or smaller.
- `orange` **Offset** moves the circle to a different part of the landscape.

**AUX** · A second sound made along the same path.

> **C3 · Ochre 50 · Grey 82 · Orange 25**

Hold a low C and turn Radius up to 82. Slowly turn Offset down to 25. Stop where a tiny turn makes a big change in tone. Try moving Radius there.

## 07-09 / Strings, steps and detune

![String machine, Chiptune, Virtual analog](pictures/07-09.png)

### 07 String machine

Play a string section with one finger.

- `blue` **07 String machine**
- `ochre` **Chord** chooses the chord you hear on each key.
- `grey` **Tone+FX** sets brightness and chorus. The chorus is weakest at 50.
- `orange` **Register** brings out different octaves in the string section.

**AUX** · The other half of the string section.

> **C3 · Ochre 50 · Grey 78 · Orange 72**

Set Tone+FX to 78 and Register to 72. Put on headphones and hold a low C. Hold Shift and turn ochre from 0 to 100. The strings spread from the centre to the left and right.

### 08 Chiptune

Each tap plays the next note of a chord.

- `blue` **08 Chiptune**
- `ochre` **Chord** chooses the notes in the chord.
- `grey` **Pattern** sets the order of the notes and how many octaves they span.
- `orange` **Wave** changes a square wave into a sharper, buzzing lead.

**AUX** · A bass line played with a triangle wave.

> **C4 · Ochre 65 · Grey 23 · Orange 83**

Select MONO on T2 so each tap advances the same pattern. On T1, set Chord to 65, Pattern to 23 and Wave to 83. Tap middle C eight times in a steady rhythm.

### 09 Virtual analog

Two oscillators that beat against each other when slightly out of tune.

- `blue` **09 Virtual analog**
- `ochre` **Detune** tunes the second oscillator. At 50 they play in unison.
- `grey` **Pulse** changes the pulse width, then adds a sharper buzz.
- `orange` **Saw** changes the shape of the second wave.

**AUX** · The difference between the two waves.

> **C3 · Ochre 57 · Grey 36 · Orange 81**

Set Pulse to 36 and Saw to 81. Hold a low C and move Detune a step or two either side of 50. Listen for the slow pulse, then turn up to 57 to hear the notes pull apart.

## 10-12 / Waveshaping, FM and vowels

![Waveshaping, Two operator FM, Granular formants](pictures/10-12.png)

### 10 Waveshaping

A simple tone that turns into a rich buzz as the wave folds.

- `blue` **10 Waveshaping**
- `ochre` **Shaper** chooses the shape of the wave before it folds.
- `grey` **Fold** adds more overtones with each fold.
- `orange` **Asymmetry** makes one side of the wave steeper than the other.

**AUX** · A second version of the folded wave.

> **C3 · Ochre 50 · Grey 82 · Orange 66**

Turn Fold down to 10. Hold a low C and slowly turn grey up to 82. Leave it there and rock Asymmetry between 50 and 66. Listen to the low note under the buzz.

### 11 Two operator FM

FM sounds ranging from hollow bass to metallic bells.

- `blue` **11 Two operator FM**
- `ochre` **Ratio** sets the pitch relationship between the two oscillators.
- `grey` **Index** turns up the amount of FM, bringing out new pitches.
- `orange` **Feedback** adds feedback either side of 50 for two kinds of grit.

**AUX** · A lower voice, one octave down.

> **C4 · Ochre 33 · Grey 77 · Orange 50**

Try a short melody with Ratio at 33 and Index at 77. Listen for the bell sound over each note. Hold Shift and turn blue up a little to add a lower voice.

### 12 Granular formants

A sustained note that can sound like a changing vowel.

- `blue` **12 Granular formants**
- `ochre` **Ratio** sets the distance between two bands of sound.
- `grey` **Formant** moves both bands together to change the vowel.
- `orange` **Shape** changes the shape of each short burst of sound.

**AUX** · A second voice in sync with the note.

> **C3 · Ochre 50 · Grey 76 · Orange 35**

Set Shape to 35 and Formant to 25. Hold a low C and slowly turn grey up to 76. Try singing “oo” then “ah” on one note. That’s the kind of change to listen for.

## 13-15 / Harmonics, wavetables and chords

![Additive, Wavetable, Chords](pictures/13-15.png)

### 13 Additive

Build a tone by bringing out different harmonics of one note.

- `blue` **13 Additive**
- `ochre` **Bumps** splits the harmonics into more groups as you turn it up.
- `grey` **Centroid** shifts the emphasis from low harmonics to high ones.
- `orange` **Slope** narrows each group to bring out individual harmonics.

**AUX** · An organ tone made with eight harmonics.

> **C3 · Ochre 32 · Grey 75 · Orange 68**

Set Bumps to 32 and Slope to 68. Hold a low C and slowly raise Centroid to 75. Listen for a higher note moving above the bass. Turn grey back to find it again.

### 14 Wavetable

Move between sounds arranged in a grid of eight rows and eight columns.

- `blue` **14 Wavetable**
- `ochre` **Bank** selects a set of waves and how smoothly they blend.
- `grey` **Row** moves through the rows of the grid.
- `orange` **Column** moves through the columns of the grid.

**AUX** · A grainier version of the same sound.

> **C4 · Ochre 50 · Grey 18 · Orange 86**

Set Row to 18. Hold middle C and turn Column from 10 to 86. Hold Shift and turn blue to 100 for AUX. Let go of Shift and repeat the sweep to hear the grainier sound.

### 15 Chords

Play a whole chord with one key.

- `blue` **15 Chords**
- `ochre` **Chord** chooses the chord type.
- `grey` **Inversion** moves the notes of the chord up or down an octave in turn.
- `orange` **Wave** moves from an organ tone to a range of synth sounds.

**AUX** · Just the root note of the chord.

> **C3 · Ochre 67 · Grey 66 · Orange 25**

Set Chord to 67 and Wave to 25. Hold a low C and raise Inversion to 66. Listen for the lowest note moving to the top of the chord. Hold Shift and turn blue to 100 to hear the root alone.

## 16-18 / Speech, swarms and noise

![Speech, Swarm, Filtered noise](pictures/16-18.png)

### 16 Speech

A voice that sings vowels or speaks words at the pitch you play.

- `blue` **16 Speech**
- `ochre` **Voice** selects a voice or a group of words.
- `grey` **Register** changes how large or small the voice sounds.
- `orange` **Sound** chooses a vowel or a word.

**AUX** · The buzz or breath behind the voice.

> **C3 · Ochre 88 · Grey 40 · Orange 64**

Set Voice to 88, Register to 40 and Sound to 64. Tap a low C. Turn orange a few steps and tap again to hear another word. Now leave orange alone and turn grey to change the voice.

### 17 Swarm

Short notes overlap to form a steady sound.

- `blue` **17 Swarm**
- `ochre` **Spread** spreads the notes further apart in pitch.
- `grey` **Density** sets how often a new note starts.
- `orange` **Length** lets each note ring longer as you turn it up.

**AUX** · The same pitches played with softer sine waves.

> **C4 · Ochre 21 · Grey 70 · Orange 83**

Set Spread to 21 and Density to 70. Hold middle C and move Length slowly from 10 to 83. Listen for the point where the gaps between the notes disappear.

### 18 Filtered noise

A hiss that follows the notes you play.

- `blue` **18 Filtered noise**
- `ochre` **Mode** selects low, middle or high frequencies from the hiss.
- `grey` **Clock** smooths a grainy crackle into a steady hiss.
- `orange` **Resonance** makes the pitch of each key easier to hear.

**AUX** · Two narrow bands of noise together.

> **C4 · Ochre 50 · Grey 28 · Orange 79**

Leave Mode at 50. Turn Clock down to 28 and Resonance up to 79. Play middle C, then the G above it. Turn Resonance down and play them again. Can you still hear the tune?

## 19-21 / Particles, plucked strings and bells

![Particles, Inharmonic string, Modal resonator](pictures/19-21.png)

### 19 Particles

Scattered drops that can sound like rain or tiny bells.

- `blue` **19 Particles**
- `ochre` **Spread** sets how far apart the drops are in pitch.
- `grey` **Density** sets how often you hear a drop.
- `orange` **Space / Q** adds echoes below 50. Above 50 each drop rings longer.

**AUX** · The dry clicks that start each drop.

> **C4 · Ochre 64 · Grey 34 · Orange 16**

Set Spread to 64 and Density to 34. Hold middle C. Turn Space / Q down to 16 and listen to the echoes between drops. Now turn it up to 80 to hear each drop ring.

### 20 Inharmonic string

A plucked string that can take on a metallic ring.

- `blue` **20 Inharmonic string**
- `ochre` **Material** changes how closely the overtones follow the string’s pitch.
- `grey` **Bright** makes the pluck softer or sharper.
- `orange` **Decay** sets how long the string rings.

**AUX** · Just the pluck, without the ringing string.

> **C3 · Ochre 76 · Grey 68 · Orange 82**

Set Bright to 68 and Decay to 82. Play a low C with Material at 25, then at 76. Hold the key each time. Listen to the high notes that linger after the pluck.

### 21 Modal resonator

A single strike that can ring like a bell.

- `blue` **21 Modal resonator**
- `ochre` **Structure** changes the pitches that ring together.
- `grey` **Bright** makes the strike softer or brighter.
- `orange` **Decay** sets how long the sound rings after the strike.

**AUX** · Just the strike, without the ringing tone.

> **C4 · Ochre 38 · Grey 65 · Orange 88**

Leave AUX mix and Width at 0. Set Structure to 38 and Bright to 65. Play middle C with Decay at 15, then at 88. Hold the key both times. If you let go early, the Field’s envelope cuts the note short.

## 22-24 / Kick, snare and hats

![Bass drum, Snare drum, Hi-hat](pictures/22-24.png)

### 22 Bass drum

A kick with a sharp click and a low note underneath.

- `blue` **22 Bass drum**
- `ochre` **Hit+Drive** adds punch, then distortion above 50.
- `grey` **Tone** brings out the click at the start of the hit.
- `orange` **Decay** sets how long the bass note lasts.

**AUX** · A second kick with a sliding pitch.

> **C2 · Ochre 75 · Grey 38 · Orange 67**

Play a low C once per beat. Set Hit+Drive to 75 and Tone to 38. Turn Decay up to 67. Try shortening it until the bass note fades just before the next beat.

### 23 Snare drum

A snare with a solid knock and a rattle of wires.

- `blue` **23 Snare drum**
- `ochre` **Snappy** blends the knock of the drum with the rattle of the wires.
- `grey` **Tone** brings out the higher notes in the drum shell.
- `orange` **Decay** sets how long the snare rattles.

**AUX** · A second snare made with two oscillators and noise.

> **C3 · Ochre 78 · Grey 57 · Orange 32**

Set Tone to 57 and Decay to 32. Play a low C on beats two and four. Turn Snappy up to 78 to hear the wires, then down to 20 to hear the drum underneath.

### 24 Hi-hat

A tight tick or a long, open hi-hat.

- `blue` **24 Hi-hat**
- `ochre` **Noise** blends the metallic ring with a hiss.
- `grey` **Cutoff** cuts more of the low end as you turn it up.
- `orange` **Decay** sets how long the hiss lasts.

**AUX** · A second hi-hat with a different metallic ring.

> **C4 · Ochre 68 · Grey 63 · Orange 84**

Set Noise to 68 and Cutoff to 63. Tap four even notes with Decay at 15, then repeat at 84. Listen for the hiss from one hit spilling into the next.

## Reading the screen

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
