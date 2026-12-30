# Omega AB-16: design

A two-row, eight-step sequencer after the Korg SQ-1 mk2 (2026). Built from the maker's manual and MIDI chart and the owner's picture of the front; none of them is in this repository. It makes no sound of its own.

## Status

First version, 2026-12-30: engine, panel, presets, tests, rack slot. Waiting for the owner's look-over. The name is provisional.

## Decisions

| Date | What | Decided |
|---|---|---|
| 2026-12-30 | Settings the original has only while it is being switched on | The power button goes through them: settings, MIDI channel, scales of one's own, and back to the steps. After FUNCTION it goes straight to the scales |
| 2026-12-30 | FUNCTION in a hurry | A right-click on a key does what is printed under it |
| 2026-12-30 | 8 V for hertz-per-volt synths | FUNCTION and the lit range key again (the original wants all three range keys at once) |
| 2026-12-30 | Which scale is being made | MODE goes to the next, and its lamp blinks (on the original the dial picks it, but the dial here belongs to the host) |
| 2026-12-30 | 0 V | Note 36, as on the family's other sequencers; at 8 V, hertz per volt, 1 V is note 36 |
| 2026-12-30 | A step's length to begin with | 1/16 of the song, one step to a SYNC IN pulse. The original starts at 1/4 and two |
| 2026-12-30 | SLIDE | A step that slides reaches the next one's voltage over half of that step, in a straight line. In the CV/SLIDE mode row B's knob makes that anything up to the whole step, and the SLIDE keys do nothing |
| 2026-12-30 | Turning round (the third mode) | The first and last steps play once |
| 2026-12-30 | Rows side by side | Each skips its own switched-off steps, so they can be of different lengths |
| 2026-12-30 | TRANSPOSE | -12 to +11 semitones: a key is a note upwards, and TRANSPOSE again takes the octave off |
| 2026-12-30 | STEP JUMP with the DAW stopped | The step sounds while its key is held |
| 2026-12-30 | The four scales of one's own | They begin as minor pentatonic, major pentatonic, Dorian and harmonic minor. With no note in it a scale lets every voltage through |
| 2026-12-30 | Switching itself off | Left out |
| 2026-12-30 | MIDI IN and OUT | Drawn only: they are the host's MIDI |

## Behaviour

**The eight modes**, from the dial's left: the rows in turn (A1, B1, A2 ...); A then B; both at once, there and back; both at once; row A with row B's knobs setting how long each gate is; row A with row B's setting how much of the step the voltage takes to arrive; row A in random order with B setting the gates; all sixteen in random order. In the two with both rows at once each has its own pair of sockets and its own MIDI channel. In the others there is one line, on both pairs, each with its own range, scale and transposition, and on row A's MIDI channel.

**The step keys** switch what MODE says: whether a step plays or rests, whether it is in the sequence at all, whether it slides into the next, or a jump to it. A rest leaves the last voltage standing.

**With the song** the step is worked out from the song's position, in every mode, the random ones too: the same place always plays the same steps. With SYNC IN patched, its pulses take over. Without a song, or with TEMPO SOURCE at Internal, SPEED sets the tempo.

**Out of the sockets:** gates of 10 V, SYNC OUT pulses of 5 V and 15 ms at each step; both can be turned upside down, and SYNC IN with them. Ranges of 1, 2 and 5 V at a volt an octave, or 8 V at hertz per volt.

**While it stands still** notes that come in on its two MIDI channels are turned into volts and gates. In the rack they are the slot's channel for row A; row B needs the slot at All.

**The keys as a piano** (TRANSPOSE and the scales): C to B on B2 to B8, the black ones on A3, A4, A6, A7 and A8.

## Panel

`Ab16Print` holds every place in the picture's pixels. Add no socket or control the picture has not got.

## Tests

`EngineTests.cpp` (every mode, rests and skipped steps, gates, slides, ranges, scales, transposition, sync in and out, the song's position, STEP JUMP, MIDI to volts) and `ProcessorTests.cpp` (notes and channels, nothing left hanging, saving, presets, every page of the keys pressed on the panel, nothing overlapping).
