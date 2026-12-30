# CLAUDE.md: Omega BC-5

Read the family [CLAUDE.md](../CLAUDE.md) first. This file holds only what is specific to the BC-5.

- **What it is:** a drum machine after the Cre8audio Boom Chick. Namespace `omega::bc5`, type id `bc5`, plugin code `Obc5`, CLAP id `com.transwarp.omega-bc5`.
- **Its original has a name, not a number**, so that name stands only in the README, the notices and [docs/bc5/design.md](../docs/bc5/design.md), never in code. Their logo and their chick are theirs: neither is on our panel.
- **Engine layout:** `Bc5Engine` holds five voices (`Bc5Voices.h`, one class a drum) and the shared `TrackPlayer`; `Bc5Memory` is what is kept besides the sequences. No JUCE in any of them.
- **The sequencer is shared** (`omega-core/Sequencer/TrackSequencer.h`, `TrackPlayer.h`, `BeatMaker.h`): nothing about this machine goes in there.
- **The sequence being played is a copy.** "sequence" says which of the 64 saves it was taken from; edits stay in the copy until SAVE. The project saves the copy too.
- **The design lives in [docs/bc5/design.md](../docs/bc5/design.md).** Keep it current in the same batch as any change.
