# Omega Volca Beats: design

A ten-part drum machine with a stutter and a sequencer of up to 64 steps, after the Korg volca beats. Laid out from the owner's picture of the front and built from what the maker publishes about it; no photo, manual, firmware or Korg sound is in this repository.

## Status

First version, 30 December 2026: sound, stutter, sequencer, panel, sixteen presets and its place in the rack. Waiting for the owner to look and listen.

## Behaviour

- **The six analogue drums** (`Audio/VolcaBeatsVoices.h`): kick, snare and toms are circuits that ring when knocked, so a new hit adds to one still sounding. The kick starts an octave sharp for a few milliseconds, as the TR-808's does; CLICK is its beater. SNAPPY is the snare's wires, white noise. The hats share one source, six square waves and noise read by a clock; GRAIN is that clock, 2.6 to 44 kHz. The closed hat shuts the open one.
- **The four recordings** (`Audio/VolcaBeatsRecordings`): clap, claves, agogo and crash, made in code, 8 bits at 31.25 kHz. PCM SPEED turns the clock two octaves either way, so slower is lower and rougher at once.
- **The stutter** strikes a part again and again: TIME from 12 ms (a roll) to 0.72 s (an echo), DEPTH how loud each hit is after the one before, and off all the way down. Each part has its own; GLOBAL STUTTER gives all ten one more, with settings of its own.
- **Sequences:** eight, each with 1 to 64 steps (the original has 16). The stutter's knobs and PCM SPEED can be recorded on every step. LENGTH, DOUBLE and the page keys are ours, on the bare strip under the sixteen keys.
- **Sockets:** SYNC IN, SYNC OUT and PHONES, a pulse every second step (or every step, from the display's menu).
- **MIDI:** the notes of the original's chart: 36 kick, 38 snare, 43 and 50 toms, 42 and 46 hats, 39 clap, 75 claves, 67 agogo, 49 crash, on any channel.

### What two hands do on the original

As on the [Volca Sample](../volcasample/design.md): FUNC is clicked on for one press, or a button right-clicked; a right-click on a step holds it, and the stutter's knobs and PCM SPEED are for that step until it is right-clicked again.

- **Separate outputs (plugin only, 2027-01-02, owner):** one for each of the ten parts. Off unless the bar above the panel says OUTPUTS: SEPARATE. How it works: [design-plugin-family.md](../design-plugin-family.md), "Separate outputs".

## Decisions

| Date | What | Decided |
|---|---|---|
| 2026-12-30 | 64 steps (owner) | Single sequences of up to 64 with motion on all of them, as on every device of the range |
| 2026-12-30 | Whose stutter it is | The original has one pair of knobs for the part that is chosen. A recorded stutter would then move to another part whenever one is chosen to edit it, so here every part keeps its own |
| 2026-12-30 | MOTION REC | The original arms it for one time round. Here the two keys say what REC writes down, and both are on to begin with; each turn is written for one time round, as there |
| 2026-12-30 | What no publication says | The drums' notes and lengths at the ends of their knobs, the hats' clock and the recordings' rate are judgements by description. A recording of a real unit would settle them |
