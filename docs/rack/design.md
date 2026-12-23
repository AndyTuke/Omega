# Omega Rack: design document

The living design for this product; **kept current as the product is built** (owner rule). The structural rules (where code lives, names, host parameters, state) are the architecture-steward's and live in [../design-plugin-family.md](../design-plugin-family.md) under "Hosting instruments: Omega Rack"; this document covers what the rack does and the order it is built in.

## Status

| Area | State |
|---|---|
| Owner decisions | Made 2026-12-23 (below) |
| Structure | Ruled by the architecture-steward 2026-12-23 |
| Stage R1 (groundwork) | Not started |
| Stages R2 to R5 | Not started |

## Owner decisions (Andy, 2026-12-23)

- Name **Omega Rack**: folder `omega-rack`, plugin code `Orck`, CLAP id `com.transwarp.omega-rack`.
- **Eight slots.** Each holds any Omega instrument (DFAM, Mother-32, Subharmonicon, Labyrinth) or nothing. The same instrument can be in several slots.
- **Omega instruments only.** No third-party plugins inside the rack.
- **Cables between instruments**, as well as the cables inside each one.
- **Plugin:** VST3 + CLAP with several outputs. **Standalone:** a basic mixer. **The mixer is in both**, feeding the main stereo output.
- **DAW automation:** macro knobs later, and the design must not rule automation out. Sixteen macro parameters are declared from the first build and do nothing until macros are built, so saved projects never see the host's parameter list change.

## Behaviour

- **Slots and panels.** The rack shows the panels of the loaded instruments stacked in one column, slot 1 at the top, each exactly as it looks in its own plugin, with its own preset bar; one status bar at the foot of the window serves every panel. The window scrolls up and down (never sideways) and zooms from 50% up to the width of the window, fitting the width by default. Each slot has a header rail: its number, its instrument, a fold arrow that hides the panel (the instrument keeps playing, its cables stay), its MIDI channel, CHANGE and REMOVE. Changing or removing an instrument asks first, since its settings and its cables to other slots are lost; loading into an empty slot does not. An empty slot shows a blank plate with one button per instrument. The rack's own panel (OUT jacks and mixer) is pinned at the bottom of the window. Layout and sizes: [design-ui.md](design-ui.md).
- **Cables.** Cables inside one instrument work as they do today. One cable layer over the whole rack lets the user drag from any jack on one panel to any jack on another. An input takes one cable; an output can feed any number of inputs. Plugging a cable from another instrument into an input that already has an internal cable replaces it. Each cable keeps its colour and is drawn as the same swinging rope as today. Cables stack the same way on the cable layer as inside one panel, across panels too (a cable can be stacked on an input of another instrument): see "Patch cables" in [../design-ui-family.md](../design-ui-family.md). The layer is the shared cable component, not a copy; a stack link names its jack by slot and input. In the rack this one layer draws and handles every cable, inside one panel or between two, so both kinds look and behave the same. A cable to a slot scrolled out of view runs off the edge towards it; a cable to a folded slot ends on its header rail; dragging a cable near the top or bottom of the stack scrolls it.
- **Timing.** Every instrument runs one sample at a time, together, at twice the host rate. A cable between instruments arrives one engine sample late (about 0.01 ms at 48 kHz) whatever order the slots are in, so audio-rate patching (FM from one instrument into another) and feedback loops between instruments work, and moving an instrument to another slot never changes its sound.
- **The rack's own panel.** Eight output jacks, OUT 1 to OUT 8. Each one is normalled to its slot's main output (what that instrument's own plugin would output), so with no cables the rack just plays each slot. Patching another jack into OUT n replaces that slot's main output on mixer channel n and aux output n.
- **Mixer.** Eight channels, one per OUT jack: level, pan, mute, solo. A master level. Every mixer control is a host parameter and can be automated now. Knobs and LED buttons on the rack panel, as on the instruments (no faders); the rack panel keeps space for the sixteen macro knobs.
- **Outputs.** Main stereo out: the mixer. Plugin only: eight aux outputs, one per OUT jack, taken before the mixer (no level, pan or mute). Each aux output is stereo, carrying the mono signal on both sides, and off by default, so a plain insert on one track behaves normally. In Bitwig the user turns them on to give each slot its own track. The Standalone has only the main out, to the sound card.
- **Clock.** Every slot follows the host's transport and tempo (in the Standalone, each instrument's own clock, as today). An instrument's sequencer can also be clocked from another instrument's clock or trigger output with a cable.
- **MIDI.** One MIDI input. Each slot has a MIDI channel setting, 1 to 16 or All. The default is the slot's own number (slot 1 hears channel 1).
- **Saving.** A project or rack preset holds the instrument in each slot with all its settings, the cables between instruments, the mixer and (later) the macros. A project also reopens the window as it was left: zoom, folded slots, scroll position, window size. Rack presets live in `Documents\Omega\Presets\Omega Rack`. Each panel's preset bar reads and writes that instrument's own preset folder, so presets are shared between an instrument's own plugin and the rack.
- **CPU.** Eight full slots run eight engines at twice the host rate. This is checked in stage R5. If eight Labyrinths are too heavy, the fix is in the engines, not a lower slot count.

## Stages

Each stage ends with something checked: a build and tests, or the owner trying it.

| Stage | Work | Done when |
|---|---|---|
| **R1. Groundwork** | (a) Product identity passed in, not read from build macros; each product's host entry point in its own `PluginEntry.cpp`; each instrument as an `-instrument` library; host sync set from outside. (b) Labyrinth moved onto the shared synth shell; the engine interface made public. (c) External inputs on the patch bay, with tests. | All four plugins build, load and sound exactly as before (Labyrinth checked against its previous build); a test target linking two instrument libraries builds without duplicate symbols. Nothing the owner sees changes. |
| **R2. Rack engine** | `omega-rack` product; slots, instrument registry, lockstep processing, cross-instrument cables, MIDI routing, save and load. No real window yet. | Tests in code: a DFAM clock patched into the Mother-32 steps its sequencer; a feedback loop between two slots stays stable; a saved rack loads back identically. |
| **R3. Rack window** | Stacked panels, scroll and zoom, load, change and remove a slot, the cable layer across panels. | The owner can build a patch across two instruments in the Standalone. |
| **R4. Outputs and mixer** | The rack panel's OUT jacks, the mixer, the eight aux outputs. | The mixer works in the Standalone; in Bitwig (VST3 and CLAP) each aux output can feed its own track. |
| **R5. Finish** | Rack presets, the macros' place in the panel (if built by then), CPU check with eight slots, manual, release notes. | Release. |

## Not yet proven

Each one is tried in a small test before anything is built on it:

- **An instrument's own panel shown inside the rack window.** JUCE allows an editor to be a child of another window, but Omega hasn't done it. The risk is how the editor scales and what it expects of its window. Checked at the start of R3.
- **Cables drawn across several panels.** Today's cable drawing only knows the jacks of one panel; the rack needs one layer that knows every jack's position on screen. Checked at the start of R3.
- **Eight aux outputs in Bitwig, in both VST3 and CLAP.** Checked at the start of R4.
- **The INTERFACE-library build** compiling each shared file exactly once in the rack binary. Checked by the end of R1.

## Later

- **Macros.** Sixteen knobs on the rack panel. Each can be assigned to any knob of any slot with a range; the host automates the macro. The parameters exist from the first build (see Owner decisions).
- **Host audio input** as a jack on the rack panel, so outside audio can be patched into an instrument (the patch bay's external inputs already allow it).
