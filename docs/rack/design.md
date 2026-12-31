# Omega Rack: design document

The living design for this product; **kept current as the product is built** (owner rule). The structural rules (where code lives, names, host parameters, state) are the architecture-steward's and live in [../design-plugin-family.md](../design-plugin-family.md) under "Hosting instruments: Omega Rack"; this document covers what the rack does and the order it is built in.

## Status

| Area | State |
|---|---|
| Owner decisions | Made 2026-12-23 (below) |
| Structure | Ruled by the architecture-steward 2026-12-23 |
| Stage R1 (groundwork) | Done (build 3) |
| Stage R2 (engine) | Built and in build 3; awaiting the stewards' sign-off |
| Stage R3 (window) | Built and in build 3, with the rack panel's OUT jacks and mixer brought forward from R4; awaiting the owner's hands-on test |
| Stages R4 (aux outputs) and R5 | Not started |
| Stage M1 (mixer page) | Built 2026-12-28; awaiting the owner's ears and eyes |
| Stage M2 (inserts) | Built 2026-12-28; awaiting the owner's ears and eyes |

## Owner decisions (Andy, 2026-12-23)

- Name **Omega Rack**: folder `omega-rack`, plugin code `Orck`, CLAP id `com.transwarp.omega-rack`.
- **Eight sound sources, and sequencers beside them** (owner, 2026-12-29). Slots 1 to 8 each hold an Omega instrument that makes sound, or nothing; slots A to H hold sequencers, which make no sound themselves, take no mixer channel and do not count as one of the eight. A synth without a sequencer of its own (the MonoPoly, say) is played by one of ours over a cable. The number of sound sources may go up later: it is one constant, `rack::numChannels`, and the sequencers' is `rack::numSequencerSlots`. A rack saved before the split opens with its sequencers moved to A to H, cables and all. The same instrument can be in several slots.
- **Omega instruments only.** No third-party plugins inside the rack.
- **Every Omega goes in the rack** (2026-12-25). An Omega instrument is not finished until it loads in a slot, so each new one is built as an `-instrument` library and registered with the rack from its first stage. mu products may join the rack later, and the rack and mu-Tronic may one day become one product. Neither is started; until then nothing in the rack may assume that every instrument is a hardware clone, or that a slot holds a patch bay with cables in it.
- **Cables between instruments**, as well as the cables inside each one.
- **Plugin:** VST3 + CLAP with several outputs. **Standalone:** a basic mixer. **The mixer is in both**, feeding the main stereo output.
- **DAW automation:** macro knobs later, and the design must not rule automation out. Sixteen macro parameters are declared from the first build and do nothing until macros are built, so saved projects never see the host's parameter list change.

## Behaviour

- **Slots and panels.** The rack shows the panels of the loaded instruments stacked in one column, the sequencers (A to H) at the top and then the sound sources (1 to 8), each exactly as it looks in its own plugin; one status bar at the foot of the window serves every panel. The window scrolls up and down (never sideways) and zooms from 50% up to the width of the window, fitting the width by default. Each slot has a header rail: its number, its instrument, a fold arrow that hides the panel (the instrument keeps playing, its cables stay), its MIDI channel, CHANGE, REMOVE and, while the panel is shown, the instrument's own preset selector. Changing or removing an instrument asks first, since its settings and its cables to other slots are lost; loading into an empty slot does not. Only loaded slots are shown, then one ADD DEVICE plate for the lowest empty slot, whose CHOOSE A DEVICE button opens a list of every device in three groups (drum machines, synths, sequencers; CHANGE opens the same list); it is gone when all eight are full. The rack's own panel (OUT jacks and mixer) is pinned at the bottom of the window. Layout and sizes: [design-ui.md](design-ui.md).
- **Cables.** Cables inside one instrument work as they do today. One cable layer over the whole rack lets the user drag from any jack on one panel to any jack on another. An input takes up to four cables, from any slots, and adds them (held within 12 V); an output can feed any number of inputs. Each cable keeps its colour and is drawn as the same swinging rope as today. Cables stack the same way on the cable layer as inside one panel, across panels too (a cable can be stacked on an input of another instrument): see "Patch cables" in [../design-ui-family.md](../design-ui-family.md). The layer is the shared cable component, not a copy; a stack link names its jack by slot and input. In the rack this one layer draws and handles every cable, inside one panel or between two, so both kinds look and behave the same. A cable to a slot scrolled out of view runs off the edge towards it; a cable to a folded slot ends on its header rail; dragging a cable near the top or bottom of the stack scrolls it.
- **Timing.** Every instrument runs one sample at a time, together, at twice the host rate. A cable between instruments arrives one engine sample late (about 0.01 ms at 48 kHz) whatever order the slots are in, so audio-rate patching (FM from one instrument into another) and feedback loops between instruments work, and moving an instrument to another slot never changes its sound.
- **The rack's own panel.** Eight output jacks, OUT 1 to OUT 8. Each one is normalled to its slot's main output (what that instrument's own plugin would output), so with no cables the rack just plays each slot. Patching another jack into OUT n replaces that slot's main output on mixer channel n and aux output n. A stereo instrument keeps its two sides through its channel, where PAN is then a balance; a mono aux output gets both sides together.
- **Mixer.** Eight channels, one per OUT jack: level, pan, mute, solo, and in the plugin OWN OUT. A master level. Every mixer control is a host parameter and can be automated now. Knobs and LED buttons on the rack panel, as on the instruments; the rack panel keeps space for the sixteen macro knobs.
- **Mixer page.** MIXER on the rack bar (Ctrl and M) puts a page in place of the slots and the rack panel, and takes it away again; the rack plays on. It shows the same channels with faders and level meters, three sends on each, and a return channel for each of three effects: MOD (chorus, flanger, phaser or echo), DELAY (in time with the rack's tempo, or in milliseconds) and REVERB (room, hall, plate or spring). MOD can also be sent to DELAY and REVERB, and DELAY to REVERB. A send is taken after the channel's level, pan, mute and solo, **also from a channel on its own output: its effects are heard in the main out.** A channel's SOLO leaves the returns playing. Picking a MOD or REVERB type sets its knobs to a sound typical of it. An effect nobody sends to sleeps and takes no processor time.
- **Insert effects.** Each channel has a place for one effect, before its level and its sends; the master has two, after its level and before the ceiling. Fourteen effects: equaliser, compressor, gate, limiter, overdrive, tape, wavefolder, bit crusher, tremolo, ring modulator, frequency shifter, comb filter, vowel filter and filter. Each has up to four knobs and an ON button. Choosing one sets its knobs to a useful start and turns it on. Changing the effect, or turning it on or off, never clicks. The limiter makes the sound 1.5 ms late, so it is on the master's list only. A place with no effect, or with ON off, leaves the sound exactly as it was.
- **Master ceiling.** Off by default. On, nothing goes over full scale: peaks are bent down softly from about -2.5 dB up. The lamp beside it lights while a peak is held down by half a decibel or more.
- **Older projects** sound exactly as before: every send starts at silence, and the inserts and the ceiling off.
- **Outputs.** Main stereo out: the mixer. Plugin only: eight aux outputs, one per mixer channel, each stereo (or mono) and off by default in the host, so a plain insert on one track behaves normally. **A channel plays in the main out or on its own output, never both** (owner's request 2026-12-23): with its OWN OUT button off (the default) it is in the main out and its aux output is silent; with OWN OUT on it leaves the main out and plays on aux output n only, after its level, pan, mute and solo (the master does not touch it; a mono aux output takes the level without the pan). If the host has that aux output off, the channel stays in the main out whatever OWN OUT says, so it never goes silent. Switching crossfades over 20 ms, so never clicks. OWN OUT is a host parameter, `Channel n Own Out`. In Bitwig the user turns the aux outputs on and the OWN OUT buttons of the channels that want their own track. (Until 2026-12-23 each aux output was a copy taken before the mixer, so a slot sounded twice once its output was on.) The Standalone has only the main out, to the sound card.
- **Tempo and play** (owner, 2026-12-28: "In Rack we need a common tempo set on the Rack header. With a master Play/Stop control there too"). The rack bar has PLAY / STOP, the tempo and TAP, for every device at once.
  - *Standalone:* the rack is the clock. PLAY starts every device together from the start of the song, STOP stops them all, and TEMPO (30 to 300 BPM) sets the tempo of all of them and of the mixer's delay. It always opens stopped; the tempo is saved with the rack. The Space bar plays and stops.
  - *In a DAW:* tempo and play state are the DAW's. The tempo is shown and cannot be changed; STOP stops the devices while the song goes on (notes played by hand still sound), and PLAY brings them back where the song is. That STOP is not saved, so a project never opens stopped.
  - A device whose own sync switch is on its internal clock keeps its own tempo, and still starts and stops with the rack. A device's own RUN takes that one device out, as in a DAW.
  - A MIDI clock is followed before either, but only while the rack is switched on. In the Standalone, the sender's start and stop work PLAY and STOP. TEMPO does not show the MIDI clock's tempo, and the mixer's delay does not follow it.
- **Clock by cable.** An instrument's sequencer can also be clocked from another instrument's clock or trigger output with a cable.
- **MIDI.** One MIDI input. Each slot has a MIDI channel setting, 1 to 16 or All. The default is the slot's own number (slot 1 hears channel 1; sequencer A hears channel 9, and H channel 16). A slot set to one channel passes it on as channel 1, so an instrument that tells channels apart (SQ-1, SY-1, Volca Sample) plays the same in every slot; set to All, the slot gets the channels as they come.
- **Saving.** A project or rack preset holds the instrument in each slot with all its settings, the cables between instruments, the mixer and (later) the macros. A project also reopens the window as it was left: zoom, folded slots, scroll position, window size, and whether the mixer page was open. Rack presets live in `Documents\Omega\Presets\Omega Rack`. Each slot's preset selector reads and writes that instrument's own preset folder, so presets are shared between an instrument's own plugin and the rack.
- **Changing what is loaded while playing** (2026-12-24). An instrument being removed or replaced fades out over about 5 ms before it goes, and the new one fades in; the other slots play on untouched. Plugging and unplugging a cable still takes effect at once, as on hardware.
- **CPU.** Eight full sound slots run eight engines at twice the host rate. Measured on GitHub (`cpu.yml`, 2026-12-31) in a Release build, eight of the same instrument, notes and patterns playing: 14 to 25 % of one processor core for most, the SDS-3 42 % and the RD-8 52 %; a sequencer slot takes under 1 % (the SQ-64, which has drums, 3 %). If eight Labyrinths are too heavy, the fix is in the engines, not a lower slot count.

## Stages

Each stage ends with something checked: a build and tests, or the owner trying it.

| Stage | Work | Done when |
|---|---|---|
| **R1. Groundwork** | (a) Product identity passed in, not read from build macros; each product's host entry point in its own `PluginEntry.cpp`; each instrument as an `-instrument` library; host sync set from outside. (b) Labyrinth moved onto the shared synth shell; the engine interface made public. (c) External inputs on the patch bay, with tests. | All four plugins build, load and sound exactly as before (Labyrinth checked against its previous build); a test target linking two instrument libraries builds without duplicate symbols. Nothing the owner sees changes. |
| **R2. Rack engine** | `omega-rack` product; slots, instrument registry, lockstep processing, cross-instrument cables, MIDI routing, save and load. No real window yet. | Tests in code: a DFAM clock patched into the Mother-32 steps its sequencer; a feedback loop between two slots stays stable; a saved rack loads back identically. |
| **R3. Rack window** | Stacked panels, scroll and zoom, load, change and remove a slot, the cable layer across panels, and the rack panel's OUT jacks and mixer (brought forward from R4). | The owner can build a patch across two instruments in the Standalone, and the mixer works there. |
| **R4. Outputs** | The eight aux outputs. | In Bitwig (VST3 and CLAP) each aux output can feed its own track. |
| **M1. Mixer page** (owner, 2026-12-28) | A page with every channel's fader, three sends, and returns for modulation, delay and reverb; meters; a master ceiling. Structure and parameters: [../design-plugin-family.md](../design-plugin-family.md), "Effects, and the rack's mixer page". | An old rack gives the same samples as before; each effect is heard on its return. |
| **M2. Inserts** | One insert effect per channel, two on the master. | Each type is heard and switches without a click. |
| **R5. Finish** | Rack presets, the macros' place in the panel (if built by then), CPU check with eight slots, manual, release notes. | Release. |

## Not yet proven

Each one is tried in a small test before anything is built on it. (Proven so far: the INTERFACE-library build, R1; an instrument's own panel inside the rack window and one cable layer across panels, R3.)

- **Eight aux outputs in Bitwig, in both VST3 and CLAP.** Checked at the start of R4.

## Later

- **Macros.** Sixteen knobs on the rack panel. Each can be assigned to any knob of any slot with a range; the host automates the macro. The parameters exist from the first build (see Owner decisions).
- **Host audio input** as a jack on the rack panel, so outside audio can be patched into an instrument (the patch bay's external inputs already allow it).
