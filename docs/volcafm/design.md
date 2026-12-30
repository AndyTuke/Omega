# Omega Volca FM: design

A digital FM synth of six voices, with an arpeggiator, a chorus, a reverb and a sequencer of up to 64 steps, after the second version of the Korg volca fm. Laid out from the owner's picture of the front and built from what the maker publishes about it; no photo, manual, firmware or Korg or Yamaha sound is in this repository.

## Status

First version, 30 December 2026: sound, sound editor, sequencer, panel, sixteen presets and its place in the rack. Waiting for the owner to look and listen.

## Behaviour

- **Sound:** six operators (sine waves that bend one another), wired in one of 32 ways, with the envelopes, scaling and LFO of a DX7. It is the FM code of Mutable Instruments' Plaits (MIT licence).
- **Programs:** 64. The first 32 are ours, the rest start as a plain sine wave. EDIT makes the PROGRAM knob choose a value of the sound, the VELOCITY slider set it, and the two OCTAVE keys step from operator to operator. SAVE keeps the sound in a place; until then the saved one is untouched. A click on the display opens the list, with names, loading and exporting.
- **DX7 files:** `.syx` with one sound or 32, from the menu or by MIDI. One sound becomes an unsaved change of the chosen program. A bank fills the half the chosen program is in, 1 to 32 or 33 to 64.
- **Knobs over the program:** attack and decay for all the operators that bend others (MODULATOR) or all that are heard (CARRIER), longer to the right; LFO RATE and P.DEPTH more or less than the program's own. The middle is the program as it is. ALGRTM fully left is the program's own wiring.
- **Sliders:** TRANSPOSE by octaves, or by semitones with TRNSPS NOTE; VELOCITY makes every note softer or harder, by up to 63.
- **VOICE MODE:** six notes, MONO, or UNISON with all six voices on one note.
- **Arpeggiator:** TYPE is rising, falling or random over one to three octaves; DIV is the length of a note, from a twelfth of a beat to four beats. It plays the keys held or the notes of the sequence, in time with it.
- **Chorus and reverb:** FUNC with keys 3 and 4 switches them; FUNC with TYPE and DIV sets how much.
- **Sequences:** sixteen, each with 1 to 64 steps (the original has 16) of up to six notes. Eleven knobs and sliders can be recorded on every step. ACTIVE STEP leaves steps out; WARP makes those left last longer, so that the sequence takes as long as before. LENGTH, DOUBLE and the page keys are ours, under the keys.
- **Sockets:** SYNC IN, SYNC OUT and PHONES.

## Decisions

| Date | What | Decided |
|---|---|---|
| 2026-12-30 | 64 steps with motion (owner) | As on every device of the range |
| 2026-12-30 | FM code | Plaits', which is open source and already in the repository, with the DX7's own order of bytes |
| 2026-12-30 | Factory sounds | Our own. Yamaha's and Korg's are theirs, and are not shipped |
| 2026-12-30 | A sequence and its program | A sequence does not remember a program, unlike the original: changing the pattern in a DAW would change the sound the host shows |
| 2026-12-30 | Loading a factory preset | Puts the 32 factory sounds back, so that a preset always sounds the same. A preset of your own keeps your sounds |
| 2026-12-30 | Recording the sliders | Recorded while they move, like the knobs, but a step cannot be held to set one |
| 2026-12-30 | What no publication says | How far the attack, decay and LFO knobs reach, and the chorus and reverb, are judgements. A recording of a real unit would settle them |
