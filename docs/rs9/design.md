# Omega RS-9: design

The RD-9's sequencer without its drums, after the Behringer RS-9. Built from the maker's printed guide and the owner's picture of the front; no manual or photo is in this repository. It makes no sound of its own.

## What it sends

- **Triggers:** a 5 V pulse at TRIG for each hit, and one at ACC with it when the step has an accent. PREFS sets how long: 1 to 10 ms, or 25 to 75 % of the step.
- **Notes:** each track's own note, as long as its trigger, at velocity 100, or 127 with an accent. They start as the usual drum notes.
- **CV:** 0 to 5 V, where LEVEL stands, or what the pattern has recorded.
- **SYNC OUT:** a pulse a step.

## Our decisions

| What | Decided |
|---|---|
| Sequencer | The family's shared one, as the RD-9's: 32 patterns of up to 64 steps, five step lengths, probability, flams, repeats, tracks with their own length, fills (the second bank plays the first's until it has its own; owner, 2026-12-31), step and note repeat |
| Default notes | The original's are not in its guide. Ours: 36, 38, 45, 47, 50, 37, 39, 42, 46, 49, so that any drum machine answers |
| Notes coming in | Play the track with that note on its sockets, and go into the pattern when recording. They are not sent out again, so nothing can go round in a circle |
| CV recording | Turning LEVEL with RECORD on writes it on the step playing. A step without a voltage keeps the last. Saved with the pattern |
| SYNC IN | While a cable is in it, it sets the pace; CLOCK sets one pulse a step, or 2, 24 or 48 to the beat |
| RESET | The next step played is the pattern's first. With the song, it falls back in at the song's next jump or start |
| Songs | As on our RD-9 ([its design](../rd9/design.md)) |
| Not here | DUMP, as on our RD-9; USB settings, as the DAW is the USB |
| Trigger level | 5 V only; the original can be opened to choose 10 V |

## Playing the SDS-3 and the SY-1

In Omega Rack: a cable from TRIG 1 to 4 to the SDS-3's MIC sockets, or to the SY-1's TRIG sockets. By notes: preset "Four Toms" has the SDS-3's four notes and "Two Voices" the SY-1's two.

## Panel

`Rs9Editor.cpp` holds every place in the picture's pixels; `rs9_face` in `tools/panel-art/render.py` makes the plate. Add no socket the picture has not got.

## Tests

`EngineTests.cpp` (triggers, accents, times, CV, sync, reset, notes in, chance, repeats, polymeter, mute) and `ProcessorTests.cpp` (notes and accents, nothing left hanging, song position, saving, nothing overlapping).
