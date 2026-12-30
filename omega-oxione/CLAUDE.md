# CLAUDE.md: Omega OXI ONE MKII

Read the family [CLAUDE.md](../CLAUDE.md) first. This file holds only what is specific to the OXI ONE MKII.

- **What it is:** eight sequencers on a grid of 128 pads, after the OXI Instruments OXI ONE MKII. It makes no sound: it sends notes and voltages. Namespace `omega::oxione`, type id `oxione`, plugin code `Oqg8`, CLAP id `com.transwarp.omega-oxione`. "Omega OXI ONE MKII" is a name we made up; the owner may still change it, the ids may not change once it is released.
- **State:** built in four stages; the first (mono, poly and multitrack sequencers) is done. What comes in each is in the design.
- **Data:** `Sequencer/OxiOnePattern.h` holds a pattern: every value in it is an atomic `Cell`, so the window writes while the audio thread plays. `OxiOneProject` holds the eight being played (`omega-core/Sequencer/PatternShelf.h` swaps them whole) and the sixteen places of each. Whoever loads, saves or swaps holds the project's lock; the audio thread never does. Patterns are not host parameters.
- **Engine:** `OxiOneEngine` works out where every line is from the place in the song, never by counting on from the last step, so chance and random order repeat. No JUCE.
- **Panel:** `OxiOneSurface` holds everything the pads, keys and knobs do and show, without JUCE, and is tested without a window. `OxiOneEditor` draws it. What the surface asks of the host is done after it lets go of the project's lock (`toDo`); keep it so, or a host saving on another thread can lock up.
- **The rubber keys are in the panel's picture** (`oxione_face` in `tools/panel-art/render.py`); `PadGrid` and `LitKey` draw only the light. A key moved in `OxiOnePrint` has to be moved there too.
- **The design lives in [docs/oxione/design.md](../docs/oxione/design.md).** Keep it current in the same batch as any change.
