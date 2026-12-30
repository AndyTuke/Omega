# CLAUDE.md: Omega Boom Chick

Read the family [CLAUDE.md](../CLAUDE.md) first. This file holds only what is specific to the Boom Chick.

- **What it is:** a drum machine after the Cre8audio Boom Chick. Namespace `omega::boomchick`, type id `boomchick`, plugin code `Obc5`, CLAP id `com.transwarp.omega-boomchick`.
- **Its original has a name, not a number**, so that name stands only in the README, the notices and [docs/boomchick/design.md](../docs/boomchick/design.md), never in code. Their logo and their chick are theirs: neither is on our panel.
- **Engine layout:** `BoomChickEngine` holds five voices (`BoomChickVoices.h`, one class a drum) and the shared `TrackPlayer`; `BoomChickMemory` is what is kept besides the sequences. No JUCE in any of them.
- **The sequencer is shared** (`omega-core/Sequencer/TrackSequencer.h`, `TrackPlayer.h`, `BeatMaker.h`): nothing about this machine goes in there.
- **The sequence being played is a copy.** "sequence" says which of the 64 saves it was taken from; edits stay in the copy until SAVE. The project saves the copy too.
- **The design lives in [docs/boomchick/design.md](../docs/boomchick/design.md).** Keep it current in the same batch as any change.
