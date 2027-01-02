# Omega Boom Chick: design

A software clone of the Cre8audio Boom Chick, a small analogue drum machine with a patch bay. The panel follows the owner's picture; the behaviour follows the maker's manual, which is read but not kept here.

## Status

First version built 2026-12-30: voices, sequencer, panel, 16 presets, a slot in the Rack. Waiting for the owner's look and listen.

## Decisions

| Date | Decision |
|---|---|
| 2026-12-30 | Named Omega Boom Chick, as the original has a name and not a number. |
| 2026-12-30 | The sequencer is new and shared (`TrackSequencer`, `TrackPlayer`): tracks with their own length and speed, and steps that carry values. The family's `DrumSequencer` stays as it is. |
| 2026-12-30 | The voices are modelled from what the manual says each does and what such circuits do. No recording of a real unit was at hand; one would settle the ranges below. |
| 2026-12-30 | GEN SEQ and EUCLID use our own rhythm makers (`BeatMaker.h`), not the maker's patterns. |
| 2026-12-30 | EDIT stays down until the next press, whatever the keys are showing, and a right-click does the same in one go: a mouse has one finger. STEP goes back to the steps. While EDIT is down TEMPO moves in tenths (FINE). A step is held with a right-click for VALUE to move. |
| 2026-12-30 | Notes are heard on every channel, so that it plays without setting up; the channel of a drum is the one it sends on. |

## Behaviour

### The voices

| Voice | How |
|---|---|
| Kick | A sine, 25 to 200 Hz, that falls quickly onto its pitch, then an overdrive after the envelope, from clean to square. |
| Snare | Two modes of a skin and high-passed noise with a level and a decay of its own, through a tilt: TONE to the left lifts the low end and takes the high end away, to the right the other way, 12 dB each. |
| Drum 1, Drum 2 | A sine that SHAPE turns into a square, SWEEP onto its pitch (left: down from above; right: up from below; middle: none), and an oscillator that bends the pitch by up to three octaves: triangle, saw, square, noise, or one of the first three with noise. The lamps show which. |
| Hats | Six square waves that do not fit together, through a high-pass filter. One voice for both: the open hat stays up for its length (5 to 500 ms) and then falls as the closed one does, and a closed one cuts it off. |

Judgements to settle by ear or against a real unit: every knob's range, how far the kick falls (2.5 times its pitch, 12 ms), the hats' six pitches, and how loud the voices are against one another.

A new hit tops the envelope up from where it is and leaves the oscillator running, so it does not click (measured in the tests: under -45 dB).

### The sequencer

- Six tracks: kick, snare, drum 1, drum 2, closed hat, open hat. Each has its own length (1 to 64), clock division (1 to 16), swing, looseness (HUMAN) and QUANTIZE.
- A step carries a shift (up to half a step early or late), a roll (1 to 8) and a chance: plays so much of the time, or on one time round of every 2 to 8.
- Where a track is follows from the count of the clock alone, so starting in the middle of a song lands where playing from its start would have. What is left to luck is worked out from the same count: a song sounds the same each time it is written to a file.
- The sequence being played is a copy of one of 64 saves. Another one takes over when the longest track is back at its first step; at once while stopped.
- Sixteen songs, each up to 32 saves in a row, going round or playing once.
- PLAY starts at step 1, or goes back to it. STOP drops out: it counts on unheard. PLAY then comes back in at the next step 1, and pressed twice at once. STOP again stops.
- LIVE: the drum keys play, and REC writes them down unquantised, as shifts. ROLL and CHANCE act as long as they are held, and are written down too.
- GEN SEQ makes a beat in one of four manners (straight, off the beat, odd, in threes, fives and sevens), each in four grades of fullness. EUCLID spreads hits evenly over a track. Both replace the steps while REC is lit or it is stopped, and otherwise play once round as a fill.

### Sockets

Seven inputs: a trigger for each voice (from 1 V; HATS plays the closed one), CLOCK (one step a pulse) and RESET. Nine outputs: each voice, CLOCK (5 ms a step), RESET (5 ms when the longest track comes round), OUTPUT and PHONES. The two MIDI sockets stand for the host's MIDI. What is struck through a socket is not sent as a note, as on the original.

### MIDI

Notes in: kick 35 and 36, snare 38 and 40, drum 1 41, 43, 45 and 61, drum 2 47, 48, 50 and 60, closed hat 42 and 82, open hat 44 and 46. Notes out: 36, 38, 43, 48, 42 and 46, velocity 100, 10 ms long.

### Not made

The original's settings reset (EDIT and CLEAR together): an Init preset does it.

- **Separate outputs (plugin only, 2027-01-02, owner):** kick, snare, the two drums and the hats. Off unless the bar above the panel says OUTPUTS: SEPARATE. How it works: [design-plugin-family.md](../design-plugin-family.md), "Separate outputs".
