# CLAUDE.md: Omega SQ-64

Read the family [CLAUDE.md](../CLAUDE.md) first. This file holds only what is specific to the SQ-64.

- **What it is:** three melody tracks and a drum track of sixteen on 64 pads, after the Korg SQ-64 with system 2.0. It makes no sound: it sends notes and voltages. Namespace `omega::sq64`, type id `sq64`, plugin code `Os64`, CLAP id `com.transwarp.omega-sq64`. The ids may not change once it is released. It is no relation of the Omega SQ-1; write either name in full.
- **Data:** a **line** plays one pattern: tracks A to C are a line each, track D sixteen. `Sequencer/Sq64Pattern.h` is a pattern, `Content` in `Sq64Project.h` a whole project, edited in place while it plays (every value an atomic `Cell`) and swapped whole when another is loaded. Whoever swaps, loads or saves holds the project's lock; the audio thread never does.
- **Projects:** the 63 not being played are kept as the trees they are saved in, checked when read. A preset replaces only the one being played: the saved ones and GLOBAL are the player's own (`playersOwn`).
- **Engine:** `Sq64Engine` works out where every line is from the place in the song, never by counting on. No JUCE.
- **Panel:** `Sq64Surface` holds everything the pads, keys and knobs do and show, without JUCE, and is tested without a window. `Sq64Editor` draws it. What the surface asks of the host is done after it has finished (`toDo`); keep it so.
- **Keys, pads, knobs and the glass are in the panel's picture** (`sq64_face` in `tools/panel-art/render.py`); the plugin draws only print and light. A key moved in `Sq64Print` has to be moved there too.
- **The design lives in [docs/sq64/design.md](../docs/sq64/design.md).** Keep it current in the same batch as any change.
