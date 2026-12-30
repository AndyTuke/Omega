# CLAUDE.md: Omega AB-16

Read the family [CLAUDE.md](../CLAUDE.md) first. This file holds only what is specific to the AB-16.

- **What it is:** a small two-row, eight-step sequencer after the Korg SQ-1 mk2. It makes no sound: it sends notes and voltages. Namespace `omega::ab16`, type id `ab16`, plugin code `Oa16`, CLAP id `com.transwarp.omega-ab16`. "Omega AB-16" is a name we made up; the owner may still change it, the ids may not change once it is released.
- **State:** first version built 2026-12-30, panel and rack slot included; waiting for the owner's look-over.
- **Engine layout:** `Ab16Engine` holds the eight ways through the steps, the two voltages with their slides, and MIDI to volts while it stands still. No JUCE. It keeps time with `omega-core/Sequencer/StepClock.h`, finds its notes with `RowNotes.h`, and `omega-core/Plugin/SequencerProcessor.h` sends them.
- **The window:** `Ab16Editor` holds the keys' meanings (steps, FUNCTION, TRANSPOSE and the settings pages); `Ab16Print` everything printed on the panel. Which page is up is not saved.
- **The design lives in [docs/ab16/design.md](../docs/ab16/design.md).** Keep it current in the same batch as any change.
