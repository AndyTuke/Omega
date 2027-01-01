# CLAUDE.md: Omega MC-202

Read the family [CLAUDE.md](../CLAUDE.md) first. This file holds only what is specific to the MC-202.

- **What it is:** a one-voice synthesizer with a two-channel note-by-note sequencer, after the Roland MC-202 MicroComposer (1983). Namespace `omega::mc202`, type id `mc202`, plugin code `O202`, CLAP id `com.transwarp.omega-mc202`.
- **The voice** (`Source/Audio/Mc202Voice`) is worked out from the component values in Roland's service notes; its filter stage is the shared `omega-core/Audio/OtaLadder.h`.
- **The sequencer** is its own (`Source/Sequencer`): `Mc202Memory` holds the notes, `Mc202Player` plays them, `Mc202Recorder` and `Mc202Composer` write them. `Mc202Composer` is what the keys do, mode by mode, and is checked against the key sequences in Roland's manual.
- **The front** (`Source/UI`): `face-mc202` is modelled by `tools/panel-art/render.py`, `Mc202Print` prints the words, `Mc202Editor` places the controls. The display is the shared `DigitDisplay` as liquid crystal.
- Roland's manual, service notes, photographs and logo stay out of the repository.
- **The design lives in [docs/mc202/design.md](../docs/mc202/design.md).** Keep it current in the same batch as any change.
