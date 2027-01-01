# Omega MC-202: design

A one-voice synthesizer with a two-channel sequencer whose notes are typed in one at a time, after the Roland MC-202 MicroComposer (1983). The owner asked for it on 2026-12-31.

## Status

First version built 2027-01-01, panel and rack slot included; waiting for the owner to look at it and listen. Its sound comes from the circuit's values and Roland's adjustment figures; no recording of a genuine one has been measured.

## Decisions

| Date | What | Decided |
|---|---|---|
| 2027-01-01 | No maker's logo, nothing taken from a photograph | The front is modelled and printed by us, with the "omega" mark where the maker's stood |
| 2027-01-01 | SHIFT with a mouse | It stays on until the next key; a right click on a key is the same as SHIFT and that key |
| 2027-01-01 | The second channel | The channel shown plays the voice; the other goes to the EXT SYNTH sockets and to MIDI channel 2, so it can play another instrument |
| 2027-01-01 | CYCLE | On in a new project, so a riff repeats. Both channels start again together when the longer one ends |
| 2027-01-01 | Editing while it plays | Allowed; the original had to be stopped |
| 2027-01-01 | A key held, or a MIDI note | Takes the voice over from the sequencer until it is let go. In PITCH mode it writes a note instead |
| 2027-01-01 | Recording | On a clock of its own, at the song's tempo when it follows the song. Notes go to the nearest tick, bar lines and the ties over them are written for you, and a pitch not tapped is kept |
| 2027-01-01 | SYNC IN | A cable in it is the clock, 24 pulses to a beat. With none, a click on its name, or SHIFT and TAPE SYNC, chooses between the TEMPO knob and the DAW's song |
| 2027-01-01 | The tape | SHIFT and SAVE opens the preset browser's save; VERIFY and LOAD only say where the browser is. The notes are the project's |
| 2027-01-01 | POWER, CAL, DC INPUT, TAPE MEMORY | Drawn, because the original has them; they do nothing |
| 2027-01-01 | What a project does not keep | The mode, the channel shown and the place in the notes |
| 2027-01-01 | A new project | Has a two-bar riff of our own in both channels |
| 2027-01-01 | Headroom | The owner heard it distort: accents are up to 14 dB above a plain note and ran into the output's limit. The output is 10 dB lower, and the presets are levelled by the riff, accents and all, with no peak in the part that bends |

## Behaviour

### Voice (`Source/Audio/Mc202Voice`)

| Part | From the circuit |
|---|---|
| Sources | Pulse, saw and a square one or two octaves down (or a narrow pulse two down), mixed by three sliders; 16', 8', 4' and 2' |
| Filter | Four equal stages round a loop whose feedback is limited by diodes. It rings by itself from about three quarters of the RES slider, and stays in tune from 20 Hz to 20 kHz |
| Envelope | Charges towards 5.33 V and turns at 4 V, so its attack is bent as the original's. Up to about 9 octaves on the filter |
| LFO | 0.12 to 26 Hz, with DELAY; up to 3.35 octaves on the filter and 5.5 semitones on the pitch |
| Accent | About 14 dB louder at full, and up to 3.4 octaves on the filter |
| Loudness | From the envelope or the gate, then a gentle fall above 7.2 kHz |
| Portamento | Only on notes marked PORTA; up to about half a second to get most of the way |

Sockets: SYNC IN and two OUT, EXT KYBD IN (CV held to semitones, GATE), BUILT-IN SYNTH and EXT SYNTH (CV and GATE), PHONES and OUTPUT.

### Sequencer (`Source/Sequencer`)

Two channels of notes. Each note has a pitch, a step (how long until the next), a gate (how long it sounds) and its PORTA and ACCENT marks. They are written in three passes, PITCH, STEP and GATE, or played in, or the pitches first and their rhythm tapped. Bars can be deleted and copied, notes put in and taken out. DOWN, NORM and UP move the small keyboard by an octave, not the notes already written.

### Panel (`Source/UI`)

`face-mc202` is modelled in Blender and measured on a photograph. `Mc202Print` prints the words, `Mc202Editor` places the controls. The display is the shared `DigitDisplay` as liquid crystal: the mode's mark on the left, CYCLE, BATT, PORTA and ACC on the right.
