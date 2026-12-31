# Omega TD-3 and TD-3-MO: design

Two bass line synthesizers with a pattern sequencer, after the Behringer TD-3 and TD-3-MO, themselves after the Roland TB-303 (1981). Built from the makers' printed guides and the owner's pictures of the fronts; no circuit diagram, manual, photo or recording is in this repository. One engine, one sequencer and one panel for both (`namespace omega::bassline` in omega-core); `Model` says which it is, and the table in `Audio/BassLineParams.h` says which knobs and switches each has.

## Sound

Both play the voice worked out from the TB-303's circuit (`Audio/BassLineCircuit.h`, described in [the TB-303's design](../tb303/design.md)) since 2026-12-30, by the owner's decision, each with what it adds.

- **Oscillator:** one, sawtooth, or a square made from it: wide on low notes, narrower going up. The TD-3-MO adds OFF, and a square an octave below (SUB OSC) at three levels.
- **Filter:** `Audio/DiodeLadder.h`, four stages that load each other as a diode ladder's do, solved without a delay in its loop. RESONANCE stops just short of whistling, as the original does.
- **Envelopes:** the filter's falls from the moment a note starts, to a tenth in 0.2 to 2.5 seconds by DECAY, and an accented note always takes the shortest. The volume's is separate, gone after three to four seconds and cut off when the gate ends. On the TD-3-MO the filter has a knob for ordinary notes and one for accented ones, 0.03 to 3 seconds each; DECAY is the volume's, silent after 0.04 to 3.2 seconds; SOFT ATTACK slows an ordinary note's start, and no note waits the 4 ms the other two do.
- **Accent:** the same envelope goes to the loudness and, through the RESONANCE knob, into a capacitor that lifts the filter. It has not emptied when the next accent comes, so a row of accents climbs. The TD-3-MO's SWEEP SPEED is the size of that capacitor; ACCENT SWEEP at 0 takes the lift away, and at 1 it also takes RESONANCE over the edge into whistling.
- **Slide:** the pitch goes to the next note through a resistor and a capacitor while the gate stays open, so the envelopes do not start again.
- **After it:** the TD-3 has a distortion pedal (`PedalDistortion`); the TD-3-MO has OVERDRIVE before the filter and a MUFFLER after the volume.
- A new note over a sounding one goes on from where the envelopes are, so nothing clicks.

## Sequencer (`Sequencer/BassLineSequencer.h`, `BassLinePatterns.h`)

64 patterns in four groups, up to 16 steps, straight or in triplets, and seven tracks of up to 255 bars. As on the original, a pattern is two lists: the notes with their octave, accent and slide, and then the timing, each step a note, a tie or a rest. The first step that is a note plays the first note, and so on.

| To | Do |
|---|---|
| Choose a pattern | PATTERN PLAY or WRITE, a white key; A and B its half of the group |
| Chain patterns | Right-click a second white key |
| Write notes | PATTERN WRITE, PITCH MODE, the keyboard; then DOWN, UP, ACCENT and SLIDE mark the note just written |
| Write timing | TIME MODE, then note, tie or rest for each step |
| Tap timing | While it plays in PATTERN WRITE: CLEAR starts the metronome, WRITE taps |
| Edit | FUNCTION, then DEL, COPY, PASTE, STEP (once a step) or the triplet key |
| Make a track | TRACK WRITE, choose a pattern, WRITE; CLEAR while it plays, and the next is the last |
| Check a track | TRACK WRITE: what stands in the bar plays, and WRITE goes on. Only a bar for which a pattern or a key was chosen changes |
| Start from a bar | Stopped, in TRACK PLAY: FUNCTION and its number, which the lamps show. A DAW's place in the song goes before it |
| Repeat from a bar | BACK in TRACK WRITE puts the sign on the bar; WRITE in TRACK PLAY (D.S.) goes back to it when the bar ends |

## Our decisions

| What | Decided |
|---|---|
| Another group while it plays | From the pattern's end. The original waits until it is stopped, but presets and the DAW choose the group here too (2026-12-31) |
| Another key | The panel's lasts until another pattern is chosen, as on the original; a keyboard's stays until its low C |
| Two keys at once | A mouse has one finger: FUNCTION stays on until it is used, the words RAND and SYNC between two keys do what both together do, and in PITCH MODE the marks go on the note just written |
| Song sync | SYNC starts at USB, which follows the DAW: playing, place and tempo. INT is the TEMPO knob |
| Playing from a keyboard | While the pattern stands still a key plays the sound: a hard one is accented, joined ones slide. While it runs a key moves the pattern, and the C below middle C puts it back |
| CH | Does nothing: a plugin has no channel to choose |
| Sounds and patterns | A sound chooses a pattern but never changes one; patterns belong to the project |
| The round face on the TD-3-MO | One of our own |
| Starting patterns | 20 lines and 2 tracks of our own |

## Checked against

Nothing of a genuine TB-303 we could be sure of was found to measure. A pack of 303-style samples served as a rough guide to how fast the harmonics fall; the numbers in the filter come from published descriptions of the circuit. The owner's ears decide.

## Panel

`UI/BassLineEditor` with `BassLinePrint` over the face each product hands it (`face-td3`, `face-td3mo` in its own `Source/UI/Art`). The case is the RD-6's, so its knobs, collars and keys are the same parts; the TD-3's knobs are in silver, the TD-3-MO's black with a red block.
