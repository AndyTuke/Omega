# CLAUDE.md: Omega BMX

Read the family [CLAUDE.md](../CLAUDE.md) first. This file holds only what is specific to the BMX.

- **What it is:** a drum machine after the Behringer BMX, itself after the Oberheim DMX (1981). Namespace `omega::bmx`, type id `bmx`, plugin code `Obmx`, CLAP id `com.transwarp.omega-bmx`.
- **State:** first version built 2026-12-27, panel and rack slot included; waiting for the owner's look-over.
- **The panel follows the owner's picture** (docs/reference/queue/bmx.png). Places are the picture's own pixels, in `BmxEditor.cpp` and `BmxPrint.h`. The faders' slots are in the face's picture (`bmx_face` in `tools/panel-art/render.py`): a fader moved in one is moved in the other. A new function goes in the screen's MENU, never on a new key.
- **What the keys do is shared with the LmDrum** (`omega-core/UI/DrumPanel.cpp`, `Plugin/DrumMachineProcessor.h`): a change there is a change to both, so look at both and run both processor tests.
- **The design lives in [docs/bmx/design.md](../docs/bmx/design.md).** Keep it current in the same batch as any change.
- **The recordings are our own**, made in code (`BmxRecordings.cpp`). Never add or trace the original's.
- **Circuit diagrams, makers' manuals, photos and memory-chip contents are never committed:** the repository is public.
