# CLAUDE.md: Omega SQ-1

Read the family [CLAUDE.md](../CLAUDE.md) first. This file holds only what is specific to the SQ-1.

- **What it is:** a small two-row, eight-step sequencer after the Korg SQ-1 mk2. It makes no sound: it sends notes and voltages. Namespace `omega::sq1`, type id `sq1`, plugin code `Oa16`, CLAP id `com.transwarp.omega-sq1`. "Omega SQ-1" is a name we made up; the owner may still change it, the ids may not change once it is released.
- **State:** first version built 2026-12-30, panel and rack slot included; waiting for the owner's look-over.
- **Engine layout:** `Sq1Engine` holds the eight ways through the steps, the two voltages with their slides, and MIDI to volts while it stands still. No JUCE. It keeps time with `omega-core/Sequencer/StepClock.h`, finds its notes with `RowNotes.h`, and `omega-core/Plugin/SequencerProcessor.h` sends them.
- **The window:** `Sq1Editor` holds the keys' meanings (steps, FUNCTION, TRANSPOSE and the settings pages); `Sq1Print` everything printed on the panel. Which page is up is not saved.
- **The design lives in [docs/sq1/design.md](../docs/sq1/design.md).** Keep it current in the same batch as any change.
