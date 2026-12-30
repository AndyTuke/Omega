# CLAUDE.md: Omega V-Keys

Read the family [CLAUDE.md](../CLAUDE.md) first. This file holds only what is specific to the V-Keys.

- **What it is:** a synth of three oscillators for chords after the Korg volca keys. Namespace `omega::vkeys`, type id `vkeys`, plugin code `Ovky`, CLAP id `com.transwarp.omega-vkeys`.
- **Engine layout:** `VKeysEngine` holds three oscillators, one envelope, one LFO, the shared `DiodeRingFilter` and `StereoDelay`, and the shared `MotionSequencer` with a `StepNotes` of one line and three notes a step. No JUCE in any of them.
- **FLUX, SMOOTH, the slower tempos, ERASE and chords held with the mouse are the family's** (`MotionSequencer`, `MotionProcessor::addFluxParameters`, `NoteKeyEditor`): another machine of the range has them too.
- **No display:** the status bar says what one would, and the settings menu is under the word SYNC.
- **The design lives in [docs/vkeys/design.md](../docs/vkeys/design.md).** Keep it current in the same batch as any change.
