# Omega BMX: design document

A close clone of the Behringer BMX, itself after the Oberheim DMX (1980). **State: queued by the owner 2026-12-25, framework only.** It loads in Omega Rack from its first stage ([../rack/design.md](../rack/design.md)).

## First understanding, not yet researched

From general knowledge, to be checked against the circuit and Behringer's guide before anything is built.

- **Voices:** bass drum, snare, closed and open hi-hat, toms, ride and crash cymbal, and percussion: tambourine, rimshot, shaker, claps.
- **Sound:** Recordings played back. The player is there: `omega-core/Audio/SteppedSample.h` and `MuLaw.h`, written for the LmDrum.
- **Panel:** pads, each with a voice behind it. 1500 x 640 like every instrument, following the owner's picture, with no maker's logo.
- **Sequencer:** the shared drum sequencer (`omega-core/Sequencer/DrumSequencer.h`).

## Research still to do

1. The circuit: which diagrams are published, and which values they give.
2. Every control and jack, from Behringer's quick start guide.
3. How hits, accents and a second hit on a sounding voice behave (`D:\Dev\lessons\audio.md`).

## Decisions for the owner

1. Its sounds are recordings in memory chips. The original chips cannot go in a public repository: use recordings of our own, or load a set the owner supplies?

## Stages

| Stage | Work |
|---|---|
| 1 | Research, then this document in full |
| 2 | Voices, played by MIDI and jacks, with tests |
| 3 | Sequencer, factory patterns, host sync |
| 4 | Panel, rack slot, presets, manual |
