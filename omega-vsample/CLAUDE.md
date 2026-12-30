# CLAUDE.md: Omega V-Sample

Read the family [CLAUDE.md](../CLAUDE.md) first. This file holds only what is specific to the V-Sample.

- **What it is:** a ten-part sample drum machine after the Korg volca sample. Namespace `omega::vsample`, type id `vsample`, plugin code `Ovsm`, CLAP id `com.transwarp.omega-vsample`.
- **State:** first version built 2026-12-30, panel and rack slot included; waiting for the owner's look and listen.
- **Engine layout:** `VSampleEngine` is the whole machine at 31.25 kHz (`VSampleVoice`, one part; `VSampleSpace.h`, the reverb and the isolator); `VSampleRecordings` makes the hundred sounds in code the first time each is needed; `VSampleMemory` is what the ten sequences and six songs keep besides their steps, which are in the shared `DrumSequencer`. No JUCE in any of them.
- **The part knobs belong to the sequence.** The 150-odd part parameters are the panel for the sequence shown; `VSampleProcessor` moves them in and out of the memory. A new knob goes in `VSampleParams.h` and nowhere else.
- **No Korg sound may enter this repository**, nor a recording of one: the factory sounds are ours.
- **The design lives in [docs/vsample/design.md](../docs/vsample/design.md).** Keep it current in the same batch as any change.
