# CLAUDE.md: Omega RD-78

Read the family [CLAUDE.md](../CLAUDE.md) first. This file holds only what is specific to the RD-78.

- **What it is:** a drum machine after the Behringer RD-78, itself after the Roland CR-78 (1978). Namespace `omega::rd78`, type id `rd78`, plugin code `Or78`, CLAP id `com.transwarp.omega-rd78`.
- **State:** framework only. No sound and no plugin target yet, and not in the build: `CMakeLists.txt` comes with the first engine code.
- **The design lives in [docs/rd78/design.md](../docs/rd78/design.md).** Keep it current in the same batch as any change.
- **Product rule:** anything generic (a block another instrument could use) goes in `omega-core`; only this instrument's own voices, parameters and presets stay here. The step sequencer is the shared `omega-core/Sequencer/DrumSequencer.h`.
- **Circuit diagrams, makers' manuals, photos and memory-chip contents are never committed:** the repository is public.
