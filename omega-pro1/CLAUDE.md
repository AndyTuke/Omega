# CLAUDE.md: Omega Pro-1

Read the family [CLAUDE.md](../CLAUDE.md) first. This file holds only what is specific to the Pro-1.

- **What it is:** a one-voice synth after the Behringer Pro-1, itself after the Sequential Circuits Pro-One (1981). Namespace `omega::pro1`, type id `pro1`, plugin code `Opr1`, CLAP id `com.transwarp.omega-pro1`.
- **State:** first version built 2026-12-27, panel and rack slot included; waiting for the owner's look-over.
- **Engine layout:** `Pro1Engine` is the whole voice with its arpeggiator and sequencer; `NoteMemory.h` the two banks and the held keys. No JUCE. `Pro1Params.h` is the one table of knobs, switches and modulation destinations; of every switch the first position is the lowest on the panel.
- **The design lives in [docs/pro1/design.md](../docs/pro1/design.md).** Keep it current in the same batch as any change.
