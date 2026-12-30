# CLAUDE.md: Omega V-Tube

Read the family [CLAUDE.md](../CLAUDE.md) first. This file holds only what is specific to the V-Tube.

- **What it is:** a bass machine with a valve after the Korg volca nubass. Namespace `omega::vtube`, type id `vtube`, plugin code `Ovtb`, CLAP id `com.transwarp.omega-vtube`.
- **Engine layout:** `VTubeEngine` holds the oscillator and its sub, two `TubeStage`s, the shared `DiodeLadder` and `PedalDistortion`, and the shared `MotionSequencer` with a `StepNotes` of one line. No JUCE in any of them.
- **A step's marks are rows of the `DrumSequencer`** after the one that switches steps on (`Row` in `VTubeParams.h`), so they are saved, copied and shifted with the steps.
- **The panel's buttons, keyboard, pages, display and motion are the family's** (`omega-core/UI/NoteKeyEditor.h` and `TouchKeyEditor.h`, `Plugin/MotionProcessor.h`): nothing about this machine goes in there.
- **The design lives in [docs/vtube/design.md](../docs/vtube/design.md).** Keep it current in the same batch as any change.
