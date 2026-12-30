# Omega Volca Kick: design

A kick drum and bass machine with a sequencer of up to 64 steps, after the Korg volca kick. Laid out from the owner's picture of the front and built from what the maker publishes about it; no photo, manual, firmware or Korg sound is in this repository.

## Status

First version, 30 December 2026: sound, sequencer, touch effects, panel, fifteen presets and its place in the rack. Waiting for the owner to look and listen.

## Behaviour

- **RESONATOR:** a filter turned up until it sings on its own, its wave rounded off by diodes. PITCH is 0 to 3 octaves above the key; fully left the first key is the lowest A of a piano, and at its first setting MIDI notes sound at their own pitch. BEND is how far above the note it starts, up to six octaves, and TIME how long it takes to fall. With FUNC lit, PITCH comes to rest on whole octaves.
- **PULSE:** a click of a little over a millisecond through a filter of its own (COLOUR).
- **AMP:** ATTACK and DECAY. A kick falls by itself; with SUSTAIN it lasts as long as its note first.
- **DRIVE and TONE:** an overdrive that gives way on one side first, and a filter that takes the top off.
- **Steps:** an ACCENT, a SLIDE (the pitch glides to the next note, which is not struck; onto silence it is), BEND REVERSE (the pitch comes up from below, by three octaves at most).
- **ROLL:** strikes the kick 1/4 to 3 times a step, whatever is written on it, at the pitch of the last note. Stopped, it rolls while a key is held down.
- **TOUCH FX:** while a key is held: the rolls, the octaves, SUSTAIN, PITCH, BEND and TIME at random with every strike, the recorded knobs left out, the last four steps round and round, every step accented, slid or reversed, and silence.
- **Sequences:** sixteen, each with 1 to 64 steps (the original has 16). Ten knobs can be recorded on every step. SWING from half a step early to three quarters of a step late. LENGTH, DOUBLE and the page keys are ours, on the bare slope under the keys.
- **Sockets:** SYNC IN, SYNC OUT and PHONES.

### What two hands do on the original

- A right-click on a key after TOUCH FX keeps its effect on until it is right-clicked again; TOUCH FX blinks meanwhile. Closing the window lets go of them all.
- FUNC is clicked on for one press, or a button right-clicked.

## Decisions

| Date | What | Decided |
|---|---|---|
| 2026-12-30 | 64 steps with motion (owner) | As on every device of the range |
| 2026-12-30 | The start of the wave | From silence always the same, so that a beat is even; over a sounding kick the wave carries on, as the original's does |
| 2026-12-30 | SWING to the other side | One knob that goes both ways from none, instead of FUNC and the knob |
| 2026-12-30 | Loop | The four steps just played; the original takes the four that follow |
| 2026-12-30 | What no publication says | The times at the ends of the knobs, the click's length, the wave's shape and what the rolls count are judgements. A recording of a real unit would settle them |
