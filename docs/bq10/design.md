# Omega BQ-10: design

A three-row, eight-step sequencer after the Behringer BQ-10, itself after the Korg SQ-10 (1978). Built from the maker's printed guide and the owner's picture of the front; no circuit diagram, manual or photo is in this repository. It makes no sound of its own.

## What it sends

- **Notes**: row A on MIDI channel 1, row B on channel 2. Row C only sends voltage.
- **Voltages**, from its sockets to other instruments in Omega Rack: the three rows, each step's trigger, the clock, and the maths and trigger circuits' outputs.

## Our decisions

| What | Decided |
|---|---|
| The eight modes | As the guide has them. The two marked for stepping by hand wait for STEP; the single ones stop at the end |
| With the song | The step is worked out from the song's position, also in the modes that go back and forth |
| A shorter pattern | A cable from a step's trigger to RESET, as on the original. The song's position then counts in that length too |
| Ranges | 1, 2, 5 or 8 V for a knob's full turn, in volts per octave or hertz per volt |
| Trigger circuits | 15 V high, as the original's |

## Panel

`Bq10Editor.cpp` holds every place in the picture's pixels and prints the panel in code. Add no socket the picture has not got.

## Tests

`EngineTests.cpp` (modes, ranges, portamento, duty, amplifiers, trigger circuits, shortened loops, song position) and `ProcessorTests.cpp` (notes and channels, nothing left hanging, song position, saving, nothing overlapping).
