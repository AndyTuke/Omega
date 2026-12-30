# Omega SQ-64: design

A sequencer of three melody tracks and sixteen drum tracks on 64 pads, after the Korg SQ-64 with its system 2.0 (2022). Built from the maker's manuals and pictures; none of them is in this repository. It makes no sound of its own.

## Status

Built 2026-12-30: engine, panel, saving, presets, sockets, a place in the Rack. Waiting for the owner's look.

## Decisions

| Date | What | Decided |
|---|---|---|
| 2026-12-30 | The sockets | The original has them on its back, each behind its mark on the front, so the panel shows the back edge above the front. MIDI IN and the two OUTs are the host's: they are drawn, and take no cable |
| 2026-12-30 | One mouse for two hands | A right-click holds a pad or a key until it is right-clicked again or another key is pressed. SHIFT stays on until it is pressed again; the computer's Shift key is SHIFT too |
| 2026-12-30 | The marks above the sockets | Light up white with what their socket carries, five volts the brightest |
| 2026-12-30 | Where a line is | Worked out from the song, as on the other sequencers. Chance and random order give the same answer at the same place |
| 2026-12-30 | Lines of different lengths | All begin again with the longest, as on the original, unless POLYRHYTHM lets a line go its own way |
| 2026-12-30 | Tempo and swing | Belong to the device and are the host's to automate, with the mutes. In a DAW the tempo is the song's |
| 2026-12-30 | A preset | Replaces the project being played. The saved projects and GLOBAL are left alone |
| 2026-12-30 | As it is new | Six projects of our own under the first pads; the one being played is empty |
| 2026-12-30 | Loading a project while it plays | At the next bar |
| 2026-12-30 | A loaded project that is changed | Is not saved until SAVE, but the DAW's project keeps the change |
| 2026-12-30 | A program change that comes in | Loads that project, if there is one |
| 2026-12-30 | What the odds of STOCH. are | Our own, new each time it is switched on, and saved with the pattern |
| 2026-12-30 | FILL | That share of the empty steps, always the same ones |
| 2026-12-30 | The loops | Are a way of playing, so they are not saved |
| 2026-12-30 | USB, power, the brightness of the screen, the maker's program | Left out |

## Behaviour

**Tracks.** A, B and C hold up to eight notes to a step, D sixteen drums of one line each. A track has sixteen patterns of up to 64 steps. Its key puts all 64 on the pads; pressed again, each track has a row of sixteen, and 1 to 4 say which bar. Right-click D and then one of the sixteen pads on the left to choose a drum.

**A pattern** has a length, a division (1/64 to 1/1, with triplets), an order (forwards, there and back, by odds, at random, each of them reversed too), its own swing if wanted, a scale and a root. Melody patterns play their notes one at a time, together, or as an arpeggio of one to four notes to a step.

**A step** (GATE) is on or off. Held, its knobs set its length (to 100 percent, tied, or tied and sliding to the next), how early or late it is, when it plays (a chance, or every so many times round, or all but those), and up to sixteen slices, even, falling or rising.

**PITCH** sets a step's notes with the knobs; pressed again, the two lower rows are a keyboard, as a piano, in fourths or by octaves, or the drum pads in four layouts. The keyboard can also transpose the track, or record over it or into it.

**MOD** is a value for each step, with some luck and a range for it, stepped, or moving in a line or a curve. It goes to the MOD socket and, over MIDI, is the notes' loudness or a controller.

**LOOP** goes round a range of steps, or any steps chosen, at 1/64 to sixteen times the speed, with some luck; let go, the line is where it would have been, or goes on from there.

**PATTERNS** chooses each track's pattern, which takes over at the end of the one before, at the bar, the beat or at once; it also copies, names and clears. With SHIFT it is the chains: up to sixteen slots for each track.

**PROJECTS** loads, saves, names and empties 64 of them.

**CONTROL** makes the pads and keys controllers and notes for another instrument, in sixteen maps.

**SHIFT** and a pad is the word under it: REVERSE, BOUNCE, STOCH., RAND., 1/32 to 1/4, TRIPLETS, RESYNC., POLYRHYTHM, CLEAR (again takes it back), and the mutes of the drums on the left; SHIFT and A to D mutes a track. SHIFT with steps held copies them.

**Recording.** REC while it plays writes what is played, to the nearest step or part of one; REC while stopped, and then a track, writes step after step, with REC for a rest and PLAY for a tie.

**GLOBAL** is how it is set up: each track's MIDI channels, the drums' notes, the voltages (Hz/V, 0.26, 0.32, 1 or 1.2 V to the octave, the note at 0 V, the range of MOD, 5 or 10 V gates, upside down if wanted), sync in and out at 2 to 48 pulses to a beat, program changes, the keyboard's kind.

**Sockets:** MOD, PITCH and GATE of each melody track, a trigger for each of the first eight drums, SYNC IN and OUT.
