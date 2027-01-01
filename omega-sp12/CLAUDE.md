# CLAUDE.md: Omega SP-12

Read the family [CLAUDE.md](../CLAUDE.md) first. This file holds only what is specific to the SP-12.

- **What it is:** a 12-bit sampling drum machine with its own recorder for segments and songs, after the E-mu Systems SP-12 (1985). Namespace `omega::sp12`, type id `sp12`, plugin code `Os12`, CLAP id `com.transwarp.omega-sp12`. Mono.
- **The circuit** (`Source/Audio/Sp12Circuit.h`) holds the component values of the service manual's drawings and what is worked out from them. `Sp12Channel` is one of the eight voices, `Sp12Filters` what follows it, `Sp12Sampler` the input, `Sp12Engine` all of it with the keys and the clock.
- **The recordings are our own**, made in code (`Sp12Recordings`). Never fetch, measure against or ship the original's memory chips, disks, or sample sets taken from one.
- **The sequencer** (`Source/Sequencer`): `Sp12Memory` holds segments and songs, `Sp12Kit` the mixes and each sound's settings, `Sp12Player` plays, `Sp12Recorder` writes what is played, `Sp12Composer` is what the keys and the display do, checked against the original's manual.
- **The player's own sounds** are in the project, in a `SampleBank`. The audio thread only asks for work on them; the processor's timer does it.
- **The front** (`Source/UI`): `face-sp12` is modelled by `tools/panel-art/render.py`, `Sp12Print` prints the words, `Sp12Editor` places the controls.
- No sockets: its one output is in the patch bay for the rack only.
- The maker's manuals, service data, photographs and logo stay out of the repository.
- **The design lives in [docs/sp12/design.md](../docs/sp12/design.md).** Keep it current in the same batch as any change.
