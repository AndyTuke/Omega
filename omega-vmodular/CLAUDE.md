# CLAUDE.md: Omega V-Modular

Read the family [CLAUDE.md](../CLAUDE.md) first. This file holds only what is specific to the V-Modular.

- **What it is:** a small modular synth after the Korg volca modular. Namespace `omega::vmodular`, type id `vmodular`, plugin code `Ovmd`, CLAP id `com.transwarp.omega-vmodular`.
- **Engine layout:** `VModularEngine` runs the modules in one order and joins them only through the `PatchBay`: the panel's thin lines are its normals. `VModularParts.h` has the two envelopes, the sample and hold and the room (the shared `TankReverb` at a slower rate). No JUCE in any of them.
- **The pins** are listed once, in `VModularPrint.h` (`place::blocks`): the print, the jacks and the test read that list. The blocks themselves are on the face, from the same places in `tools/panel-art/render.py`: move both together.
- **BOUNCE and STOCH.** are the family's (`StepOrder` in `DrumPlayer.h`).
- **No display:** the status bar says what one would, and the settings menu is under the word SYNC.
- **The design lives in [docs/vmodular/design.md](../docs/vmodular/design.md).** Keep it current in the same batch as any change.
