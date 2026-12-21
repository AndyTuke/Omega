# DFAM: design document

The living design for this product; **kept current as the product is built** (owner rule). Written in Omega's own words from [../reference/DFAM.pdf](../reference/README.md). Working title: see the owner ruling in [../design-plugin-family.md](../design-plugin-family.md). Not started: Labyrinth is built first, and the shared parts it needs go into omega-core.

## Status

| Area | State |
|---|---|
| Behaviour brief | Outline below; to be written in full when this product is next |
| Everything else | Not started; product name open (backlog #1) |

## Decisions

| Date | Decision | Why |
|---|---|---|
| 2026-12-21 | Called by the Moog name for now | Personal use, not for release (owner) |

## Behaviour (outline)

- **Sources**: two oscillators (triangle or square each; hard sync of 2 to 1; FM from 1 into 2) and noise, which an external input can replace. Three-channel mixer.
- **Filter**: switchable low-pass or high-pass 4-pole (24 dB per octave) ladder, resonance to self-oscillation.
- **Envelopes**: three decay-only envelopes (pitch, filter, amplitude), 1 ms attack; the amplitude envelope also has a slow (100 ms) attack. Every amount knob is bipolar, centre meaning none. Decay times about 10 ms to 10 s, each with a CV input.
- **Sequencer**: 8 steps, a pitch knob (about ±5 V) and a velocity knob (0 to 5 V) per step. Velocity scales all three envelopes and lengthens their decay; minimum velocity is silent. A switch sends the pitch row to both oscillators, oscillator 2 only or neither. Run/stop, advance and trigger buttons; tempo about 0.7 Hz to 700 Hz; the clock is itself a voltage-controlled oscillator, so tempo can be patched.
- **Patch bay**: 24 jacks, 15 inputs and 9 outputs, several normalled (trigger, velocity).
