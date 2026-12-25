# CLAUDE.md: Omega BMX

Read the family [CLAUDE.md](../CLAUDE.md) first. This file holds only what is specific to the BMX.

- **What it is:** a drum machine after the Behringer BMX, itself after the Oberheim DMX (1980). Namespace `omega::bmx`, type id `bmx`, plugin code `Obmx`, CLAP id `com.transwarp.omega-bmx`.
- **State:** framework only. No sound and no plugin target yet, and not in the build: `CMakeLists.txt` comes with the first engine code.
- **The design lives in [docs/bmx/design.md](../docs/bmx/design.md).** Keep it current in the same batch as any change.
- **Product rule:** anything generic (a block another instrument could use) goes in `omega-core`; only this instrument's own voices, parameters and presets stay here. The step sequencer is the shared `omega-core/Sequencer/DrumSequencer.h`.
- **Circuit diagrams, makers' manuals, photos and memory-chip contents are never committed:** the repository is public.
