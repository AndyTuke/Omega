# CLAUDE.md: Omega BQ-10

Read the family [CLAUDE.md](../CLAUDE.md) first. This file holds only what is specific to the BQ-10.

- **What it is:** a three-row, eight-step voltage sequencer with maths and trigger circuits after the Behringer BQ-10, itself after the Korg SQ-10 (1978). It makes no sound: it sends notes and voltages. Namespace `omega::bq10`, type id `bq10`, plugin code `Obq1`, CLAP id `com.transwarp.omega-bq10`.
- **State:** first version built 2026-12-27, panel and rack slot included; waiting for the owner's look-over.
- **Engine layout:** `Bq10Engine` holds the counter with its eight modes, the three rows, portamento, the adding and log amplifiers and the trigger circuits. No JUCE. It keeps time with `omega-core/Sequencer/StepClock.h`; `omega-core/Plugin/SequencerProcessor.h` turns rows A and B into MIDI notes.
- **The design lives in [docs/bq10/design.md](../docs/bq10/design.md).** Keep it current in the same batch as any change.
