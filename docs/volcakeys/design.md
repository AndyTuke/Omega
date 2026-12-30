# Omega Volca Keys: design

A synth with three oscillators for chords, and a sequencer of up to 64 steps, after the Korg volca keys. Laid out from the owner's picture of the front and built from what the maker publishes about it; no photo, manual, firmware or Korg sound is in this repository.

## Status

First version, 30 December 2026: sound, sequencer, panel, sixteen presets and its place in the rack. Waiting for the owner to look and listen.

## Behaviour

- **VOICE:** POLY, a sawtooth for each of three notes; UNISON, all three on one note; OCTAVE, the third an octave up; FIFTH, the third a fifth up; UNISON RING and POLY RING, square waves, each multiplied by the next one's. DETUNE pulls the oscillators apart, up to nearly a semitone.
- **One filter, envelope and LFO for all three notes.** The first key starts the envelope and more keys join it, as on the original. A fourth note takes the place of the oldest. A chord let go together rings on whole.
- **OCTAVE:** at 8' MIDI notes sound at their own pitch. The panel's keys are F2 to G4.
- **Filter:** the Volca Bass's diode ring (`omega-core/Audio/DiodeRingFilter.h`), 12 dB an octave.
- **Envelope:** attack, decay, sustain; the release is as long as the decay. EG INT sends it to the pitch (up to two octaves) and to the cutoff.
- **LFO:** saw, triangle or square, to pitch and cutoff. TRIGGER SYNC starts it with every note.
- **Delay:** 12 ms to 0.9 s, darker with each repeat; FEEDBACK is how loud it is too. TEMPO DELAY makes TIME parts of a beat, from an eighth to a whole one. METRONOME clicks on every beat and silences the delay, as on the original.
- **Sequences:** eight, each with 1 to 64 steps (the original has 16) of up to three notes. Thirteen knobs can be recorded on every step: the clear ones, as on the original. SMOOTH glides between them. TEMPO 1/1, 1/2 and 1/4 slow the steps down whatever clock they follow. FLUX writes notes down where they were played instead of on the steps. STEP TRIGGER starts the envelope again on every step of a held note. LENGTH, DOUBLE and the page keys are ours, on the bare strip under the keys.
- **Sockets:** SYNC IN, SYNC OUT and PHONES, a pulse every second step (or every step: click the word SYNC).

### What two hands do on the original

- A right-click on a key holds it down, for a chord; a plain click lets go of all of them.
- FUNC is clicked on for one press, or a button right-clicked. A right-click on FUNC makes the sixteen naturals the steps; there a right-click on a step holds it, and the knobs are for that step.
- ERASE (FUNC and REC) goes on until it is clicked again. While stopped it records one step after another: right-click the first notes of a chord, then click the last.

## Decisions

| Date | What | Decided |
|---|---|---|
| 2026-12-30 | 64 steps with motion (owner) | As on every device of the range |
| 2026-12-30 | Editing steps | The original has no key for it. A right-click on FUNC, so the panel stays as in the picture |
| 2026-12-30 | What no publication says | The times at the ends of the knobs, how far DETUNE goes, how the ring modulator is mixed and the delay's darkness are judgements. A recording of a real unit would settle them |
