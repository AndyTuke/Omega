# CLAUDE.md: Omega LmDrum

Read the family [CLAUDE.md](../CLAUDE.md) first. This file holds only what is specific to the LmDrum.

- **What it is:** a drum machine after the Behringer LmDrum, itself after the Linn LM-2 LinnDrum (1982). Namespace `omega::lmdrum`, type id `lmdrum`, plugin code `Olmd`, CLAP id `com.transwarp.omega-lmdrum`.
- **State:** framework only. No sound and no plugin target yet, and not in the build: `CMakeLists.txt` comes with the first engine code.
- **The design lives in [docs/lmdrum/design.md](../docs/lmdrum/design.md).** Keep it current in the same batch as any change.
- **Product rule:** anything generic (a block another instrument could use) goes in `omega-core`; only this instrument's own voices, parameters and presets stay here. The step sequencer is the shared `omega-core/Sequencer/DrumSequencer.h`.
- **Circuit diagrams, makers' manuals, photos and memory-chip contents are never committed:** the repository is public.
