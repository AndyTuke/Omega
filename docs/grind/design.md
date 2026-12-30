# Omega Grind: design

A synthesizer with one digital oscillator of many sounds, an analogue-style filter and a 32-step sequencer, after the Behringer Grind. Laid out from the owner's picture of the front and built from what the maker publishes about it; no photo, manual or firmware is in this repository.

## Status

First version, 29 December 2026: sound, sequencer, arpeggiator, panel, 34 sockets, fifteen presets and its place in the rack. Waiting for the owner to look and listen.

## Behaviour

- **Oscillator** (`Audio/MacroOscillator`): Plaits by Emilie Gillet (Mutable Instruments), under the MIT licence, in `ThirdParty/plaits`; its credit is in `THIRD_PARTY_NOTICES.txt`. It runs at its own 47872 Hz and is brought to the engine's rate by a 32-point resampler. Two are kept, so another model fades in over 5 ms.
- **Banks:** BANK goes red (A), green (B) and yellow (C). A and B are the twenty printed on the panel: Plaits' first sixteen, and four of ours for the ones Behringer added (super saw, FM drum, cowbell, toms; `Audio/AddedModels.h`). C is the eight sounds Plaits gained later.
- **Filter:** four stages, low-pass or high-pass, moved by the envelope or the LFO either way.
- **VCA MODE:** ENV, the envelope sets the loudness; LPG, a low-pass gate, which dims the sound as it fades; ON, always open, for the models that die away by themselves.
- **Sequencer** (`Sequencer/GrindSequencer`, over `omega-core/Sequencer/NoteSequencer.h`): 64 patterns of up to 32 steps, each with a note, gate length, ratchet, rest, accent and glide. The first bank comes with eight patterns, which the presets use.
- **Arpeggiator** (`omega-core/Sequencer/Arpeggiator.h`): eight orders, with hold.
- **Sockets:** 13 out, 21 in. The oscillator goes to the filter, KB CV to its pitch, GATE to the envelope and ENV to the VCA until a cable is put in.

### What two hands do on the original

| Original | Here |
|---|---|
| Hold SHIFT and press | Click SHIFT on; or right-click, or hold the computer's Shift key and click |
| Hold BANK and turn TIMBRE or MORPH | Right-click BANK: the two knobs are the low-pass gate's colour and decay until it is clicked again |
| Hold MODEL and turn HARMONICS | Right-click MODEL: the knob is FREQUENCY's range |
| Hold a step | SHIFT and the step's key opens it: the keys set its note, TEMPO its gate length (with SHIFT, its ratchet), GLIDE its glide |

## Decisions

| Date | What | Decided |
|---|---|---|
| 2026-12-29 | Oscillator | Plaits' own code (owner: "open source so we should be able to clone that"). Our few changes are marked `Omega:`; "Plaits" and "Mutable Instruments" are not on the panel or in the product's name |
| 2026-12-29 | Bank C | The original has two banks. The eight newer sounds are free with the code, so the same button reaches them in a third colour, and no control was added |
| 2026-12-29 | One `model` parameter of 28 | The bank follows from it, so a preset or a host cannot ask for a pair that does not exist |
| 2026-12-29 | Shared sequencer | The parts it has in common with the Mother-32 and the MonoPoly moved to omega-core first, and those two play from them |
| 2026-12-29 | Loudness between models | Plaits' own level for each model; ours for the four we added |
| 2026-12-29 | On the case's edge | What the TEMPO socket takes, what ASSIGN carries, SONG SYNC and STEPS PER BEAT: settings the original has in its software, or that only a plugin needs |
| 2026-12-30 | Low-pass gate's colour and decay | They set the gate of VCA MODE as well as the oscillator's inner one: decay eight times as fast to eight as slow, colour from one that dims as it falls to one that only gets quieter |
| 2026-12-30 | Recording | A note written into the pattern is heard as it is played |
| 2026-12-30 | Emptying a pattern | PATTERN, then HOLD / REST: the picture has no control for it |

## Sound rules

A new note goes on from where the last one is: 53 dB below the sound with the envelope, 51 dB with the low-pass gate. Every switch fades, 48 dB down or better.

## Panel

`GrindEditor.cpp` holds every place, in the picture's pixels; `grind_face` in `tools/panel-art/render.py` is the case, the black plate and the orange bands, with the same map. The lettering and the twenty symbols are printed by `GrindPrint.cpp`. The switches are the shared `SlideSwitch` as a round-collared toggle. Add no socket or control the picture has not got, beyond those on the case's edge.

## Tests

`EngineTests.cpp` (20: every model heard, tuning, loudness at every rate, sequencer, song sync, clicks) and `ProcessorTests.cpp` (starts and stops, an edited step saved, silent on load, every preset heard, nothing overlapping).
