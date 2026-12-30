# CLAUDE.md: Omega V-Beats

Read the family [CLAUDE.md](../CLAUDE.md) first. This file holds only what is specific to the V-Beats.

- **What it is:** a ten-part drum machine after the Korg volca beats. Namespace `omega::vbeats`, type id `vbeats`, plugin code `Ovbt`, CLAP id `com.transwarp.omega-vbeats`.
- **Engine layout:** `VBeatsEngine` holds ten voices (`VBeatsVoices.h`), a stutter for each, and the shared `MotionSequencer`; `VBeatsRecordings` makes the four recordings in code. No JUCE in any of them.
- **The panel's buttons, pages, display and motion are the family's** (`omega-core/UI/TouchKeyEditor.h`, `Plugin/MotionProcessor.h`): nothing about this machine goes in there.
- **Eleven stutters:** one a part, and an eleventh voice of the sequencer (`allParts`) for GLOBAL STUTTER.
- **No Korg sound may enter this repository**, nor a recording of one: the four recordings are ours.
- **The design lives in [docs/vbeats/design.md](../docs/vbeats/design.md).** Keep it current in the same batch as any change.
