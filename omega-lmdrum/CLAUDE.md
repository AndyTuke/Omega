# CLAUDE.md: Omega LmDrum

Read the family [CLAUDE.md](../CLAUDE.md) first. This file holds only what is specific to the LmDrum.

- **What it is:** a drum machine after the Behringer LmDrum, itself after the Linn LM-2 LinnDrum (1982). Namespace `omega::lmdrum`, type id `lmdrum`, plugin code `Olmd`, CLAP id `com.transwarp.omega-lmdrum`.
- **State:** first version built 2026-12-26, panel and rack slot included; waiting for the owner's look-over.
- **The panel follows the owner's picture** (docs/reference/queue/lmdrum.png). Places are the picture's own pixels, in `LmDrumEditor.cpp` and `LmDrumPrint.h`. The sliders' slots are in the face's picture (`lmdrum_face` in `tools/panel-art/render.py`): a slider moved in one is moved in the other. A new function goes in the screen's MENU, never on a new key.
- **The design lives in [docs/lmdrum/design.md](../docs/lmdrum/design.md).** Keep it current in the same batch as any change.
- **What the keys do is shared with the BMX** (`omega-core/UI/DrumPanel.cpp`, `Plugin/DrumMachineProcessor.h`): a change there is a change to both, so look at both and run both processor tests.
- **Product rule:** anything generic (a block another instrument could use) goes in `omega-core`; only this instrument's own voices, parameters and presets stay here. The step sequencer is the shared `omega-core/Sequencer/DrumSequencer.h`.
- **The recordings are our own**, made in code (`LmDrumRecordings.cpp`). Never add, trace or measure our way back to the original's.
- **Circuit diagrams, makers' manuals, photos and memory-chip contents are never committed:** the repository is public.
