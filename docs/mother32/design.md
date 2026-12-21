# Mother-32: design document

The living design for this product; **kept current as the product is built** (owner rule). Written in Omega's own words from [../reference/Mother 32.pdf](../reference/README.md). Working title: see the owner ruling in [../design-plugin-family.md](../design-plugin-family.md). Not started: Labyrinth is built first.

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

- **Sources**: one oscillator (sawtooth or pulse, with pulse width) and an LFO (triangle or square, about 0.1 Hz to 350 Hz). A voltage-controlled mixer blends the oscillator against noise or an external input.
- **Modulation**: oscillator and filter each choose LFO or envelope as source, with an amount; the oscillator's goes to frequency or pulse width; the filter has a polarity switch.
- **Filter**: switchable low-pass (resonant) or high-pass (non-resonant) 24 dB ladder.
- **Envelope and VCA**: attack and decay with a sustain on/off switch; the VCA follows the envelope or stays on.
- **Sequencer**: up to 32 steps, 64 stored patterns in 8 banks of 8. Per step: note, rest, accent, glide, gate length, ratchet 1 to 4; swing is global. Keyboard mode and step-edit mode. MIDI in and an assignable output (default accent).
- **Patch bay**: 32 jacks including a small utility voltage-controlled mixer.
