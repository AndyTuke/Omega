# Omega RD-78: design document

A close clone of the Behringer RD-78, itself after the Roland CR-78 (1978). **State: queued by the owner 2026-12-25, framework only.** It loads in Omega Rack from its first stage ([../rack/design.md](../rack/design.md)).

## First understanding, not yet researched

From general knowledge, to be checked against the circuit and Behringer's guide before anything is built.

- **Voices:** bass drum, snare, rimshot, hi-hat, cymbal, maracas, claves, cowbell, high and low bongo, low conga, tambourine, guiro and a "metallic beat".
- **Sound:** Analogue circuits: rings, noise and envelopes, modelled from the original's schematic as the SDS-3 was.
- **Panel:** 16 step keys and preset rhythms. 1500 x 640 like every instrument, following the owner's picture, with no maker's logo.
- **Sequencer:** the shared drum sequencer (`omega-core/Sequencer/DrumSequencer.h`).

## Research still to do

1. The circuit: which diagrams are published, and which values they give.
2. Every control and jack, from Behringer's quick start guide.
3. How hits, accents and a second hit on a sounding voice behave (`D:\Dev\lessons\audio.md`).

## Decisions for the owner

1. The original's preset rhythms: decode them from the circuit or a chart, as was done for the Mini Pops 7?

## Stages

| Stage | Work |
|---|---|
| 1 | Research, then this document in full |
| 2 | Voices, played by MIDI and jacks, with tests |
| 3 | Sequencer, factory patterns, host sync |
| 4 | Panel, rack slot, presets, manual |
