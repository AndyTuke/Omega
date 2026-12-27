# CLAUDE.md: Omega 1601

Read the family [CLAUDE.md](../CLAUDE.md) first. This file holds only what is specific to the 1601.

- **What it is:** a sixteen-step voltage sequencer after the Behringer 1601, itself after the ARP 1601 (1976). It makes no sound: it sends notes and voltages. Namespace `omega::seq1601`, type id `seq1601`, plugin code `O160`, CLAP id `com.transwarp.omega-seq1601`.
- **State:** first version built 2026-12-27, panel and rack slot included; waiting for the owner's look-over.
- **Engine layout:** `Seq1601Engine` is the counter, the busses, the clock and the quantizers. No JUCE. It keeps time with `omega-core/Sequencer/StepClock.h`; `omega-core/Plugin/SequencerProcessor.h` turns its rows into MIDI notes.
- **The design lives in [docs/seq1601/design.md](../docs/seq1601/design.md).** Keep it current in the same batch as any change.
