# CLAUDE.md: Omega V-Trio

Read the family [CLAUDE.md](../CLAUDE.md) first. This file holds only what is specific to the V-Trio.

- **What it is:** a bass machine with three oscillators after the Korg volca bass. Namespace `omega::vtrio`, type id `vtrio`, plugin code `Ovtr`, CLAP id `com.transwarp.omega-vtrio`.
- **Engine layout:** `VTrioEngine` holds three oscillators, one envelope, one LFO, the shared `DiodeRingFilter` (omega-core/Audio), and the shared `MotionSequencer` with a `StepNotes` of three lines. No JUCE in any of them.
- **The panel's buttons, keyboard, pages, display and motion are the family's** (`omega-core/UI/NoteKeyEditor.h` and `TouchKeyEditor.h`, `Plugin/MotionProcessor.h`): nothing about this machine goes in there.
- **Motion has one voice** for the whole sequence; the three lines share it.
- **The design lives in [docs/vtrio/design.md](../docs/vtrio/design.md).** Keep it current in the same batch as any change.
