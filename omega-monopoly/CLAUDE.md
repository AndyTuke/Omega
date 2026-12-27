# CLAUDE.md: Omega MonoPoly

Read the family [CLAUDE.md](../CLAUDE.md) first. This file holds only what is specific to the MonoPoly.

- **What it is:** a four-oscillator synth after the Behringer MonoPoly, itself after the Korg Mono/Poly (1981). Namespace `omega::monopoly`, type id `monopoly`, plugin code `Ompy`, CLAP id `com.transwarp.omega-monopoly`.
- **State:** first version built 2026-12-27, panel and rack slot included; waiting for the owner's look-over.
- **Engine layout:** `MonoPolyEngine` is the whole voice with its arpeggiator; `KeyAssigner.h` shares the oscillators out among the keys and holds the chord. No JUCE. `MonoPolyParams.h` is the one table of knobs and choices; of every slide switch the first choice is the lowest position.
- **The design lives in [docs/monopoly/design.md](../docs/monopoly/design.md).** Keep it current in the same batch as any change.
