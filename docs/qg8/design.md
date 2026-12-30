# Omega QG-8: design

Eight sequencers on a grid of 128 pads, after the OXI Instruments OXI ONE MKII (2025). Built from the maker's manual and pictures of the front; none of them is in this repository. It makes no sound of its own.

## Status

Built in four stages. The first two are done, 2026-12-30. The name is provisional.

| Stage | What | State |
|---|---|---|
| 1 | Mono, poly and multitrack sequencers; the step's settings, accumulator, conditions; patterns; recording; sockets | done |
| 2 | Chord, stochastic and matriceal sequencers; harmoniser, arpeggiators, roller, generators, RANDOM | done |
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
| 2026-12-30 | A tune made up by luck (STCH) | Lives in the pattern's own steps, a rest as a muted step, so it is saved, copied, and kept when the mode is changed to MONO |
| 2026-12-30 | Density of a tune | The fourteenth column, which the original leaves empty |
| 2026-12-30 | A tune's notes outside the scale | Shown in red, and never played |
| 2026-12-30 | A matrix's step pads (MATR) | The trigger lane's are clicked on and off. In the other lanes a click holds the step, and the knobs set it; a second click on a lane's pad spreads it over all the pads |
| 2026-12-30 | The harmoniser | A follower's degrees are the notes of the leader's chord, the lowest nearest to its own root. SCAL turned below its first scale, then ROOT says whose |
| 2026-12-30 | An arpeggio's rhythm | Its ticks stay on the song's grid; its order begins again with each new chord |
| 2026-12-30 | The chord types, the drum rhythms and the presets | Our own |
| 2026-12-30 | Bluetooth, USB, power, the maker's app | Left out |

## Behaviour

**Eight sequencers**, each with a pattern of up to 128 steps, a scale and root, a swing and a MIDI channel. MONO holds one note to a step, POLY up to seven, MULTITRACK is eight lines of one note each, every line with its own length, division, direction, swing and channel.

**CHORD** holds a chord to a step: 32 types, half of them of the scale's notes and half by name; seven ways to lay it out, one of which leads smoothly from chord to chord; spread upwards; strummed up or down; a bass note under it, on its own channel if wanted. On the keyboard the four columns on the right choose the chord and the top row keeps twelve of the player's own.

**STOCHASTIC** makes up a tune: how likely each of the twelve notes is, which octaves, how many steps play, and how many are made anew each time round, for pitch and for rhythm. At none it stays as it is.

**MATRICEAL** is four tracks side by side, each of ten lanes of sixteen steps: triggers, note, interval (which adds up as it goes), pulses (how long a step lasts), velocity, octave, gate, chance, retrigger and glide. Every lane has its own length, direction and division, and every step its own chance; RLen sends them all back to their beginning.

**The harmoniser:** a sequencer can take its notes from the chords of another that is in CHORD or POLY.

**Arpeggiators:** one for the steps of POLY and CHORD, one for the keys held, twelve orders each, up to seven octaves up or down, with pulses spread over a length and repeats after each. LATCH keeps the keys down. The roller strikes the held keys over and over at one of eight rates.

**Generators:** GEN writes pulses spread evenly over a length, with a second set and notes chosen from those there; SHIFT and RANDOM write a new pattern, or change its pitches, order or feel. RANDOM alone plays the pattern a little differently each time and leaves it as it is, and so do the drums made up on a multitrack's first three lines (GEN, third page).

**A step** has its note or notes, velocity, gate (2 to 99 percent, tied, or overlapping), up to 15 repeats with a ramp and their own chance, a length of up to 15 steps, a place up to 45 percent early or late, a chance or a condition (every so many times round, as the last one did, the first time, only with FLOW), a random range, a glide for its voltage, and an accumulator that moves its pitch each time it plays: wrapping round, turning at the ends, starting again or stopping there.

**A line** goes forwards, backwards, there and back (with or without the ends twice), at random or like a drunk, at ten divisions from a bar to 1/64.

**Patterns:** sixteen places for each sequencer. While it plays, one that is loaded waits for the end of the pattern, for a number of bars, or not at all (Setup, In).

**Recording** from the pads as a keyboard or from MIDI, to the nearest step or as loosely as it was played; or step by step.

**Out of the sockets:** each CV carries a sequencer's pitch or velocity, each GATE its notes, an accent or a clock; a gate can be turned upside down. CLOCK OUT at 24, 4, 2 or 1 pulses to a beat; CLOCK IN the same.

**Tempo:** the song's, its own, MIDI clock or CLOCK IN (CONFIG).

## Panel

`Qg8Print` holds every place in the picture's pixels, `Qg8Surface` what everything does. The pads show the pattern: the sequencer's colour for a note, darker while it is tied, white and red for notes above and below the rows that are shown.

## Tests

`EngineTests.cpp` (timing, every direction, conditions, repeats, the accumulator, launching, recording, the sockets, chords, arpeggios, tunes by luck, matrices, following, and 1,500 random changes while it plays), `SurfaceTests.cpp` (what the pads, keys and knobs do, and 40,000 presses at random) and `ProcessorTests.cpp` (notes to the host, tempo and MIDI clock, saving, damaged projects, presets, the window).
