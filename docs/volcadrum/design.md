# Omega Volca Drum: design

A six-part digital drum machine with a sequencer of up to 64 steps, after the Korg volca drum. Laid out from the owner's picture of the front and built from what the maker publishes about it; no photo, manual, firmware or Korg sound, kit or program is in this repository.

## Status

First version, 30 December 2026: sound, sequencer, panel, sixteen kits, fifteen presets and its place in the rack. Waiting for the owner to look and listen.

## Behaviour

- **A layer:** a sound source (sine, saw, or noise through a high-pass, low-pass or band-pass filter), a pitch modulator (rise-fall, oscillate, random) and an envelope (linear, exponential, or four quick peaks and a fall). SELECT goes through all 45 combinations; the drawings on the display can be clicked too. PITCH, MOD AMOUNT and RATE, EG ATTACK and RELEASE and LEVEL are the layer's own. For noise, PITCH is the filter's.
- **A part:** two layers, then BIT (bit reduction), FLD (wave folder), DRV (overdrive), GAN (level before the mix) and PAN, and SEND into the wave guide. QPI keeps its pitches to semitones.
- **LAYER 1/2:** the first, the second, or both, when a knob that is turned sets the two alike.
- **WAVE GUIDE:** a tube or a string that all the parts ring through. DECAY to 12 seconds, BODY from dull to bright, TUNE from 2 kHz down to 5 Hz, where it is an echo.
- **Steps:** a step can have a chance of being played, be cut in 2 to 16 slices, and have an accent of its own strength.
- **ACT. STEP** is for each part by itself: a part closes over the steps it leaves out and goes round sooner than the others.
- **CHOKE:** of the parts that have it only one sounds at a time; of two on the same step, the one with the lower number.
- **Kits and programs:** sixteen of each. A kit is every part's sound, the wave guide and the chokes. A program is a sequence with its recorded knobs and the number of its kit.
- **Sequences:** 1 to 64 steps (the original has 16). PITCH, AMOUNT, RATE, ATTACK, RELEASE of both layers, SEND, and the wave guide's three knobs can be recorded on every step. LENGTH, DOUBLE and the page keys are ours, on the slope under the lights.
- **Notes:** C2 to F2 play the six parts on any channel; any other note plays the part of its channel, 1 to 6.
- **Sockets:** SYNC IN, SYNC OUT and PHONES, in stereo.

### What two hands do on the original

- **EDIT/STEP** lit makes the keys steps, LEVEL and SELECT VALUE and PARAM, and the two buttons beside it SLICE and ACCENT.
- A step that is right-clicked is held until it is right-clicked again: VALUE is then its chance, its slices or its accent, and the clear knobs set that step alone.
- FUNC is clicked on for one press, or a button right-clicked.
- **Separate outputs (plugin only, 2027-01-02, owner):** one for each of the six parts, before the resonator. Off unless the bar above the panel says OUTPUTS: SEPARATE. How it works: [design-plugin-family.md](../design-plugin-family.md), "Separate outputs".

## Decisions

| Date | What | Decided |
|---|---|---|
| 2026-12-30 | 64 steps with motion (owner) | As on every device of the range |
| 2026-12-30 | The sound of a sequence | Goes with the kit on the panel; loading a program loads its kit, playing another sequence from the host or in a chain does not |
| 2026-12-30 | A hit over a sounding one | The wave and the envelope carry on from where they are, so it never clicks |
| 2026-12-30 | Chance | Depends on the place in the song, so a song plays the same every time |
| 2026-12-30 | SWING to the other side | One knob that goes both ways from none, instead of FUNC and the knob |
| 2026-12-30 | What no publication says | The ranges of the knobs, how the modulators and the peaks move, the resonator's losses and how much an accent adds are judgements. A recording of a real unit would settle them |
