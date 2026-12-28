# Omega Pro-1: design

A one-voice synthesizer after the Behringer Pro-1, itself after the Sequential Circuits Pro-One (1981). Built from the makers' printed guides and the owner's picture of the front; no circuit diagram, manual, photo or recording is in this repository.

## Signal path

- **Oscillators** (`omega-core/Audio/SyncOscillator.h`): sawtooth and pulse, band-limited, with hard sync corrected inside the sample. Measured: whatever lies between the harmonics of a synched sound is 79 dB or more below it. B also makes a triangle, can stop following the keyboard, and in LO FREQ runs seven octaves lower as a second LFO.
- **Mixer**: oscillator A, oscillator B, and noise. A cable in EXT takes the noise's place.
- **Filter**: the family's four-stage ladder (`RingingLadder`), which whistles at full RESONANCE.
- **Envelopes** (`omega-core/Audio/AdsrEnvelope.h`): a capacitor charged and let go through resistors, so a new note starts from where the last one is and never clicks (note over note: 61 dB below the sound).
- **Modulation**: the filter's envelope, oscillator B and the LFO, each by the WHEEL or DIRECT, into five places that listen to one, the other or neither. The wheel is MIDI's, plus the `modWheel` parameter, plus the MOD WH CV socket.

## Notes

- NORMAL sounds the lowest key and does not restart the envelopes; RETRIG sounds the last and does.
- The arpeggiator plays the held keys upwards, or up and down. RECORD while it runs latches it.
- The sequencer has two banks of 64 notes, all the same length. RECORD with SEQUENCER at a bank writes each key; the first clears the bank. RECORD to PLAY and back writes a rest, as on the original. Keys transpose it while it plays.
- REPEAT restarts the envelopes with the LFO, or with GATE/CLK, while a key is held.

## Our decisions

| What | Decided |
|---|---|
| Song sync | Drives the sequencer and arpeggiator only; the LFO stays at its knob. Two small switches under the frames, which the original does not have |
| Starting the sequencer | Turning SEQUENCER to a bank starts it, as on the original; with SONG SYNC on it then waits for the song. A project never loads playing by itself |
| POLY | The original chains machines. Here oscillator A gets the lowest key and B the highest |
| FREQUENCY knobs | Seven semitones each way; OCTAVE covers four |
| Pitch bend | Two semitones each way |
| OSC CV | A cable replaces the keyboard's pitch, as its socket's switch does on the original. 0 V is the low C (note 36), as the 1601 and the BQ-10 mean it |
| GATE/CLK | A cable plays the envelopes whether or not REPEAT/EXT is on; the original wants it on. Two cables from a sequencer are then enough |
| Noise is as loud at every sample rate | Each random value is held longer at high rates (28 December 2026) |

## Panel

`Pro1Editor.cpp` holds every place, measured in the picture's pixels, and prints the panel in code on the family's black metal with walnut ends. The panel is narrower for its height than the picture, so knobs and their scales are drawn a little smaller and stay round. The MIDI socket is `midi_socket` in `tools/panel-art/render.py`. Add no socket or control the picture has not got, beyond the two song switches.

## Tests

`EngineTests.cpp` (13: sync, envelope times, tuning, key priorities, arpeggiator, sequencer, song position, modulation, sockets, clicks, random settings) and `ProcessorTests.cpp` (song position, saving, not playing on load, every preset heard, nothing overlapping).
