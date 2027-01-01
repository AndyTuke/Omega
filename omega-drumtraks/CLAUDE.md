# CLAUDE.md: Omega Drumtraks

Read the family [CLAUDE.md](../CLAUDE.md) first. This file holds only what is specific to the Drumtraks.

- **What it is:** a digital drum machine with its own pattern and song recorder, after the Sequential Circuits Drumtraks Model 400 (1983). Namespace `omega::drumtraks`, type id `drumtraks`, plugin code `Odtk`, CLAP id `com.transwarp.omega-drumtraks`.
- **The circuit** (`Source/Audio/DrumtraksCircuit.h`) holds the component values of the service manual's drawings and what is worked out from them; `DrumtraksEngine` is the six channels, the keys and the clock.
- **The recordings are our own**, made in code (`DrumtraksRecordings`). Never fetch, measure against or ship the original's memory chips, or sample sets taken from one.
- **The sequencer** (`Source/Sequencer`): `DrumtraksMemory` holds the patterns and songs, `DrumtraksPlayer` plays them, `DrumtraksRecorder` writes what is played, `DrumtraksComposer` is what the keys and displays do, checked against the original's manual.
- **The front** (`Source/UI`): `face-drumtraks` is modelled by `tools/panel-art/render.py`, `DrumtraksPrint` prints the words, `DrumtraksEditor` places the controls.
- No sockets: its one output is in the patch bay for the rack only.
- The maker's manual, service data, photographs and logo stay out of the repository.
- **The design lives in [docs/drumtraks/design.md](../docs/drumtraks/design.md).** Keep it current in the same batch as any change.
