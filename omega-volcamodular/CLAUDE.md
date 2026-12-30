# CLAUDE.md: Omega Volca Modular

Read the family [CLAUDE.md](../CLAUDE.md) first. This file holds only what is specific to the Volca Modular.

- **What it is:** a small modular synth after the Korg volca modular. Namespace `omega::volcamodular`, type id `volcamodular`, plugin code `Ovmd`, CLAP id `com.transwarp.omega-volcamodular`.
- **Engine layout:** `VolcaModularEngine` runs the modules in one order and joins them only through the `PatchBay`: the panel's thin lines are its normals. `VolcaModularParts.h` has the two envelopes, the sample and hold and the room (the shared `TankReverb` at a slower rate). No JUCE in any of them.
- **The pins** are listed once, in `VolcaModularPrint.h` (`place::blocks`): the print, the jacks and the test read that list. The blocks themselves are on the face, from the same places in `tools/panel-art/render.py`: move both together.
- **BOUNCE and STOCH.** are the family's (`StepOrder` in `DrumPlayer.h`).
- **No display:** the status bar says what one would, and the settings menu is under the word SYNC.
- **The design lives in [docs/volcamodular/design.md](../docs/volcamodular/design.md).** Keep it current in the same batch as any change.
