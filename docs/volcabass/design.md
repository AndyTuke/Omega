# Omega Volca Bass: design

A bass machine with three oscillators and a sequencer of up to 64 steps, after the Korg volca bass. Laid out from the owner's picture of the front and built from what the maker publishes about it, its service sheet included; no photo, manual, firmware or Korg sound is in this repository.

## Status

First version, 30 December 2026: sound, sequencer, panel, sixteen presets and its place in the rack. Waiting for the owner to look and listen.

## Behaviour

- **Three oscillators**, each a saw or a square, each with a PITCH of an octave either way: a semitone either side of the middle without steps, for detuning, then whole notes. VCO GROUP has them play three sequences, two (1 with 2, and 3), or one. OCTAVE moves all of them; at 2, where it starts, MIDI notes sound at their own pitch.
- **One filter, envelope, LFO and amplifier for all three**: a new note on any line starts the envelope again for the others too. An oscillator goes on ringing after its key until another line plays.
- **The filter** (`omega-core/Audio/DiodeRingFilter.h`) is the circuit of the service sheet, solved sample by sample: a ring of diodes in place of two resistors, and an amplifier of eleven times whose diodes clip it inside the resonant loop. So a loud chord damps the resonance, and PEAK whistles only near its top. 12 dB an octave.
- **Envelope:** attack, then decay. SUSTAIN holds it while a key is down. AMP EG makes it the loudness too; without, the key is.
- **LFO:** to loudness, pitch and cutoff, any of them. The triangle runs freely; the square starts with every note.
- **Sequences:** eight, each with 1 to 64 steps (the original has 16), three lines each, a slide on any step. Eleven knobs can be recorded on every step (the original has no motion recording; the owner wants it on every device of the range). LENGTH, DOUBLE and the page keys are ours, on the bare strip under the keys.
- **Sockets:** SYNC IN, SYNC OUT and PHONES, a pulse every second step (or every step, from the display's menu).
- **MIDI:** notes on any channel play the chosen oscillator's line; the pitch wheel bends two semitones. SLIDE TIME has no knob on the original either: it is in the host's list of parameters.

### What two hands do on the original

As on the [Volca Sample](../volcasample/design.md): FUNC is clicked on for one press, or a button right-clicked; a right-click on a step holds it, and the knobs are for that step until it is right-clicked again.

## Decisions

| Date | What | Decided |
|---|---|---|
| 2026-12-30 | 64 steps with motion (owner) | As on every device of the range, though this original records no knobs. TEMPO and VOLUME are left out of it |
| 2026-12-30 | Where motion is switched | The panel has no key for it, so it is in the display's menu: play this sequence's recorded knobs, or clear them |
| 2026-12-30 | A step with no note yet | The original refuses to switch it on. Here it gets the key played last, as the mouse has one finger |
| 2026-12-30 | What no publication says | The envelope's and the LFO's times at the ends of their knobs, and how far each moves the cutoff, are judgements from the circuit. A recording of a real unit would settle them |
