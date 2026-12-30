# CLAUDE.md: Omega Volca Bass

Read the family [CLAUDE.md](../CLAUDE.md) first. This file holds only what is specific to the Volca Bass.

- **What it is:** a bass machine with three oscillators after the Korg volca bass. Namespace `omega::volcabass`, type id `volcabass`, plugin code `Ovtr`, CLAP id `com.transwarp.omega-volcabass`.
- **Engine layout:** `VolcaBassEngine` holds three oscillators, one envelope, one LFO, the shared `DiodeRingFilter` (omega-core/Audio), and the shared `MotionSequencer` with a `StepNotes` of three lines. No JUCE in any of them.
- **The panel's buttons, keyboard, pages, display and motion are the family's** (`omega-core/UI/NoteKeyEditor.h` and `TouchKeyEditor.h`, `Plugin/MotionProcessor.h`): nothing about this machine goes in there.
- **Motion has one voice** for the whole sequence; the three lines share it.
- **The design lives in [docs/volcabass/design.md](../docs/volcabass/design.md).** Keep it current in the same batch as any change.
