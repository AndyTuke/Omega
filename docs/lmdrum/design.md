# Omega LmDrum: design document

A close clone of the Behringer LmDrum, itself after the Linn LM-2 LinnDrum (1982). **State: queued by the owner 2026-12-25, framework only.** It loads in Omega Rack from its first stage ([../rack/design.md](../rack/design.md)).

## First understanding, not yet researched

From general knowledge, to be checked against the circuit and Behringer's guide before anything is built.

- **Voices:** bass drum, snare, sidestick, closed and open hi-hat, three toms, two congas, ride and crash cymbal, cabasa, tambourine, cowbell, claps.
- **Sound:** Recordings played back. Needs a sample voice in `omega-core/Audio`, shared by the BMX and the LmDrum.
- **Panel:** pads, each with a voice behind it. 1500 x 640 like every instrument, following the owner's picture, with no maker's logo.
- **Sequencer:** the shared drum sequencer (`omega-core/Sequencer/DrumSequencer.h`).

## Research still to do

1. The circuit: which diagrams are published, and which values they give.
2. Every control and jack, from Behringer's quick start guide.
3. How hits, accents and a second hit on a sounding voice behave (`D:\Dev\lessons\audio.md`).

## Decisions for the owner

1. As with the BMX: which recordings? Settle both together, as they share a sample voice.

## Stages

| Stage | Work |
|---|---|
| 1 | Research, then this document in full |
| 2 | Voices, played by MIDI and jacks, with tests |
| 3 | Sequencer, factory patterns, host sync |
| 4 | Panel, rack slot, presets, manual |
