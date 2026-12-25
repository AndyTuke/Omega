# CLAUDE.md: Omega Mini Pops 7

Read the family [CLAUDE.md](../CLAUDE.md) first. This file holds only what is specific to the Mini Pops 7.

- **What it is:** a drum machine after the Behringer Mini Pops 7 (MP-7), itself after the Korg Mini Pops 7 (1966). Namespace `omega::minipops7`, type id `minipops7`, plugin code `Omp7`, CLAP id `com.transwarp.omega-minipops7`.
- **State:** the 20 rhythms (`Source/Sequencer/MiniPopsRhythms.h`) and their tests. No sound and no plugin target yet, so nothing of it can reach a release.
- **The design lives in [docs/minipops7/design.md](../docs/minipops7/design.md).** Keep it current in the same batch as any change.
- **Product rule:** anything generic (a block another instrument could use) goes in `omega-core`; only this instrument's own voices, parameters and presets stay here. The step sequencer is the shared `omega-core/Sequencer/DrumSequencer.h`.
- **Circuit diagrams, makers' manuals, photos and memory-chip contents are never committed:** the repository is public.
