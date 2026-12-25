# CLAUDE.md: Omega RD-6

Read the family [CLAUDE.md](../CLAUDE.md) first. This file holds only what is specific to the RD-6.

- **What it is:** a drum machine after the Behringer RD-6, itself after the Roland TR-606 (1981). Namespace `omega::rd6`, type id `rd6`, plugin code `Ord6`, CLAP id `com.transwarp.omega-rd6`.
- **State:** framework only. No sound and no plugin target yet, and not in the build: `CMakeLists.txt` comes with the first engine code.
- **The design lives in [docs/rd6/design.md](../docs/rd6/design.md).** Keep it current in the same batch as any change.
- **Product rule:** anything generic (a block another instrument could use) goes in `omega-core`; only this instrument's own voices, parameters and presets stay here. The step sequencer is the shared `omega-core/Sequencer/DrumSequencer.h`.
- **Circuit diagrams, makers' manuals, photos and memory-chip contents are never committed:** the repository is public.
