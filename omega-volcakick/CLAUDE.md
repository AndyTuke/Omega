# CLAUDE.md: Omega Volca Kick

Read the family [CLAUDE.md](../CLAUDE.md) first. This file holds only what is specific to the Volca Kick.

- **What it is:** a kick drum and bass machine after the Korg volca kick. Namespace `omega::volcakick`, type id `volcakick`, plugin code `Ovth`, CLAP id `com.transwarp.omega-volcakick`.
- **Engine layout:** `VolcaKickEngine` is one voice: a sine wave held in bounds by diodes (the filter that sings on its own), a pulse through its own filter, one envelope, a drive and a tone filter, with the shared `MotionSequencer` and a `StepNotes` of one note a step. No JUCE in any of them.
- **A step's slide and accent are its note's; which way it bends is a row of the `DrumSequencer`** (`reverseRow`).
- **TOUCH FX is played, not set:** `VolcaKickProcessor::setEffects` takes the keys now held down. It is no parameter and is not saved.
- **Every kick from silence starts at the same place in its wave**; one struck over another carries the wave on, or it would click. Keep both.
- **The design lives in [docs/volcakick/design.md](../docs/volcakick/design.md).** Keep it current in the same batch as any change.
