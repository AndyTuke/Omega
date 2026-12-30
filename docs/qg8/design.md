# Omega QG-8: design

Eight sequencers on a grid of 128 pads, after the OXI Instruments OXI ONE MKII (2025). Built from the maker's manual and pictures of the front; none of them is in this repository. It makes no sound of its own.

## Status

Built in four stages. The first is done, 2026-12-30: engine, panel, presets, saving, tests, rack slot. The name is provisional.

| Stage | What | State |
|---|---|---|
| 1 | Mono, poly and multitrack sequencers; the step's settings, accumulator, conditions; patterns; recording; sockets | done |
| 2 | Chord, stochastic and matriceal sequencers; harmoniser, arpeggiators, generators, RANDOM | to do |
| 3 | Domino, Saga and the MIDI file player; modulation lanes, LFOs, the voltage inputs | to do |
| 4 | Arranger, FLOW's loops, groove, snapshots, PERFORM | to do |

Keys whose stage has not come say NOT YET on the screen.

## Decisions

| Date | What | Decided |
|---|---|---|
| 2026-12-30 | The sockets | The original has them on its back, so the panel shows the back edge above the front. Nothing was added to the front |
| 2026-12-30 | One mouse for two hands | A key the original wants held stays down here: SHIFT for the next press; INIT, END, COPY and PASTE until they are used; MUTE and FLOW until pressed again. A right-click holds any pad. The computer's Shift key is SHIFT too |
| 2026-12-30 | Tying notes | Drag along a row |
| 2026-12-30 | Removing a step in the bars of VEL, GATE and REPT | Press its lowest pad again |
| 2026-12-30 | Where a line is | Worked out from the song, as on the other sequencers. Chance and random order give the same answer at the same place |
| 2026-12-30 | 0 V | Note 36, as on the family's other sequencers |
| 2026-12-30 | Which sequencer MIDI plays | The one that is shown |
| 2026-12-30 | Sockets to begin with | Sequencer 1 plays CV 1 and GATE 1, and so on |
| 2026-12-30 | An empty place that is loaded | Keeps the sequencer's mode, scale and channels |
| 2026-12-30 | Bluetooth, USB, power, the maker's app | Left out |

## Behaviour

**Eight sequencers**, each with a pattern of up to 128 steps, a scale and root, a swing and a MIDI channel. MONO holds one note to a step, POLY up to seven, MULTITRACK is eight lines of one note each, every line with its own length, division, direction, swing and channel.

**A step** has its note or notes, velocity, gate (2 to 99 percent, tied, or overlapping), up to 15 repeats with a ramp and their own chance, a length of up to 15 steps, a place up to 45 percent early or late, a chance or a condition (every so many times round, as the last one did, the first time, only with FLOW), a random range, a glide for its voltage, and an accumulator that moves its pitch each time it plays: wrapping round, turning at the ends, starting again or stopping there.

**A line** goes forwards, backwards, there and back (with or without the ends twice), at random or like a drunk, at ten divisions from a bar to 1/64.

**Patterns:** sixteen places for each sequencer. While it plays, one that is loaded waits for the end of the pattern, for a number of bars, or not at all (Setup, In).

**Recording** from the pads as a keyboard or from MIDI, to the nearest step or as loosely as it was played; or step by step.

**Out of the sockets:** each CV carries a sequencer's pitch or velocity, each GATE its notes, an accent or a clock; a gate can be turned upside down. CLOCK OUT at 24, 4, 2 or 1 pulses to a beat; CLOCK IN the same.

**Tempo:** the song's, its own, MIDI clock or CLOCK IN (CONFIG).

## Panel

`Qg8Print` holds every place in the picture's pixels, `Qg8Surface` what everything does. The pads show the pattern: the sequencer's colour for a note, darker while it is tied, white and red for notes above and below the rows that are shown.

## Tests

`EngineTests.cpp` (timing, every direction, conditions, repeats, the accumulator, launching, recording, the sockets), `SurfaceTests.cpp` (what the pads, keys and knobs do, and 40,000 presses at random) and `ProcessorTests.cpp` (notes to the host, tempo and MIDI clock, saving, damaged projects, presets, the window).
