# CLAUDE.md: Omega RD-9

Read the family [CLAUDE.md](../CLAUDE.md) first. This file holds only what is specific to the RD-9.

- **What it is:** a drum machine after the Behringer RD-9, itself after the Roland TR-909 (1983). Namespace `omega::rd9`, type id `rd9`, plugin code `Ord9`, CLAP id `com.transwarp.omega-rd9`.
- **State:** framework only. No sound and no plugin target yet, and not in the build: `CMakeLists.txt` comes with the first engine code.
- **The design lives in [docs/rd9/design.md](../docs/rd9/design.md).** Keep it current in the same batch as any change.
- **Product rule:** anything generic (a block another instrument could use) goes in `omega-core`; only this instrument's own voices, parameters and presets stay here. The step sequencer is the shared `omega-core/Sequencer/DrumSequencer.h`.
- **Circuit diagrams, makers' manuals, photos and memory-chip contents are never committed:** the repository is public.
