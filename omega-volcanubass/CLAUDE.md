# CLAUDE.md: Omega Volca Nubass

Read the family [CLAUDE.md](../CLAUDE.md) first. This file holds only what is specific to the Volca Nubass.

- **What it is:** a bass machine with a valve after the Korg volca nubass. Namespace `omega::volcanubass`, type id `volcanubass`, plugin code `Ovtb`, CLAP id `com.transwarp.omega-volcanubass`.
- **Engine layout:** `VolcaNubassEngine` holds the oscillator and its sub, two `TubeStage`s, the shared `DiodeLadder` and `PedalDistortion`, and the shared `MotionSequencer` with a `StepNotes` of one line. No JUCE in any of them.
- **A step's marks are rows of the `DrumSequencer`** after the one that switches steps on (`Row` in `VolcaNubassParams.h`), so they are saved, copied and shifted with the steps.
- **The panel's buttons, keyboard, pages, display and motion are the family's** (`omega-core/UI/NoteKeyEditor.h` and `TouchKeyEditor.h`, `Plugin/MotionProcessor.h`): nothing about this machine goes in there.
- **The design lives in [docs/volcanubass/design.md](../docs/volcanubass/design.md).** Keep it current in the same batch as any change.
