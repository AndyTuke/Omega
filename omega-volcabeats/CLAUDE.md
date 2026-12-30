# CLAUDE.md: Omega Volca Beats

Read the family [CLAUDE.md](../CLAUDE.md) first. This file holds only what is specific to the Volca Beats.

- **What it is:** a ten-part drum machine after the Korg volca beats. Namespace `omega::volcabeats`, type id `volcabeats`, plugin code `Ovbt`, CLAP id `com.transwarp.omega-volcabeats`.
- **Engine layout:** `VolcaBeatsEngine` holds ten voices (`VolcaBeatsVoices.h`), a stutter for each, and the shared `MotionSequencer`; `VolcaBeatsRecordings` makes the four recordings in code. No JUCE in any of them.
- **The panel's buttons, pages, display and motion are the family's** (`omega-core/UI/TouchKeyEditor.h`, `Plugin/MotionProcessor.h`): nothing about this machine goes in there.
- **Eleven stutters:** one a part, and an eleventh voice of the sequencer (`allParts`) for GLOBAL STUTTER.
- **No Korg sound may enter this repository**, nor a recording of one: the four recordings are ours.
- **The design lives in [docs/volcabeats/design.md](../docs/volcabeats/design.md).** Keep it current in the same batch as any change.
