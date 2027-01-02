# Omega Volca Sample: design

A sample drum machine with ten parts, a hundred sounds and a sequencer of up to 64 steps that remembers every knob, after the Korg volca sample. Laid out from the owner's picture of the front and built from what the maker publishes about it; no photo, manual, firmware or Korg sound is in this repository.

## Status

First version, 30 December 2026: sound, sequencer, songs, panel, your own samples, sixteen presets and its place in the rack. Waiting for the owner to look and listen.

## Behaviour

- **The sound** (`Audio/VolcaSampleEngine`): 16-bit samples played at 31.25 kHz, the original's published rate, so nothing above 15.6 kHz comes out. Speed is changed by reading faster or slower with straight-line interpolation and no filter before it: slowed-down samples keep their mirror images, sped-up ones fold over. That, and not a low bit depth, is the machine's grit. The last stage rounds to 16 bits. A clean converter then brings it to the host's rate, so our own steps add nothing.
- **Ten parts, eight at once.** Each has a sample, start, length, hi cut, speed (±48 semitones), a pitch envelope, level, pan and a loudness envelope, and can loop, play backwards and go through the reverb.
- **The hundred sounds** (`Audio/VolcaSampleRecordings`) are made in code when a sequence first needs one: twelve kicks, ten snares, claps and rims, hats, toms, percussion, cymbals, basses, stabs and chords, keys, voices and effects.
- **Your own sounds** (`omega-core/Persistence/SampleBank`): drop a sound file on the panel, or on a part's key, or use the list behind the display. It is brought to 31.25 kHz mono and saved in the project, up to 4 MB in all, as much as the original's memory.
- **Presets and your own sounds:** a factory preset, and Init, leave your own sounds where they are; a preset you saved brings its own.
- **Sequences:** ten, each with 1 to 64 steps (the original has 16), its own ten sounds and a place for every knob on every step (motion). LENGTH, DOUBLE and the page keys are ours, on the bare strip under the sixteen keys. Steps can be left out, and the sequence closes over them. LEVEL, PAN and SPEED move smoothly within a step.
- **Songs:** six, each up to sixteen sequences in a row.
- **Isolator:** BASS and TREBLE from nothing to +6 dB, at the host's rate, as it is the one analogue part.
- **Sockets:** SYNC IN, SYNC OUT and PHONES, a pulse every second step (or every step, from the display's menu).
- **MIDI:** keys from C2 (36) play parts 1 to 10 on any channel; other keys on channels 2 to 10 play that channel's part.

### What two hands do on the original

| Original | Here |
|---|---|
| Hold FUNC and press | Click FUNC on, then press: it goes off after one use. Or right-click a button |
| Hold a step and turn a knob | Right-click the step in STEP MODE: the knobs are for it until it is right-clicked again |
| Hold a place in a song and turn SAMPLE | The same: right-click the place |
| Hold MEMORY and press a key | Click MEMORY, then the key |
| Hold MUTE and press parts | Click MUTE, then the parts; click MUTE again when done |
| Power-on settings (sync, clock) | In the menu behind the display |

- **Separate outputs (plugin only, 2027-01-02, owner):** one for each of the ten parts, before the isolator and the reverb. Off unless the bar above the panel says OUTPUTS: SEPARATE. How it works: [design-plugin-family.md](../design-plugin-family.md), "Separate outputs".

## Decisions

| Date | What | Decided |
|---|---|---|
| 2026-12-29 | Bit depth | The maker gives 31.25 kHz and 16 bits. The owner thought 12 bits; the roughness comes from the low rate and the plain way it changes speed, so that is what is modelled |
| 2026-12-29 | What no publication says | Straight-line interpolation, a hi cut of two poles, a tank reverb and the isolator's corners are judgements. A recording of a real unit (one sample at speeds 0, −12 and −24, with hi cut open and half) would settle them |
| 2026-12-29 | Factory sounds | Our own, made in code: Korg's may not be shared |
| 2026-12-29 | The part knobs and the host | The parameters stand for the sequence shown; the memory holds all ten. Its values are atomic, so any thread may change them, like the steps |
| 2026-12-30 | Keys | Flat pads on the panel's face with a lamp each, as in the picture; a part, a lamp and lettering shared with the family (`LedButton::Look::touch`) |
| 2026-12-30 | A new instrument | Starts with a plain beat in sequence 1; the other nine are empty |
| 2026-12-30 | 64 steps (owner) | The original chains sequences of 16, and cannot record motion over the chain. Every device of this range gets single sequences of up to 64, with motion on all of them, and a LENGTH key and page arrows in the panel's own style, always on the strip under the keys |
| 2026-12-30 | While a song plays | The knobs stay as they were: the sequences go by too fast to show |
