# Omega — future feature ideas

Ideas not scheduled for any current work. **Always ask before implementing.** When working on current features, avoid architectural decisions that close these off.

For shipped features see [DevelopmentHistory.md](DevelopmentHistory.md).

## Status legend

- 🟢 **Open**: not started, no architectural blockers
- 🟡 **Partial blocker**: current code shape needs a localised refactor first
- 🔵 **Deferred**: understood, parked until release or an external action

## Scheduled

Taken into the plan by the owner on 2026-12-23 as one product, Omega Rack. Design: [rack/design.md](rack/design.md); structural rules: [design-plugin-family.md](design-plugin-family.md), "Hosting instruments: Omega Rack".

### Patching between Omega plugins

Delivered inside the rack: cables between the jacks of instruments in different slots, one engine sample of delay each, feedback allowed. Patching between separate plugin instances on different host tracks is not planned: a host runs tracks on its own threads in no fixed order, so it could never be sample-locked. It stays possible: the patch bay's external inputs do not care who writes them.

### A combined rack

Omega Rack: eight slots, each holding any Omega instrument or nothing, compiled into one plugin (VST3, CLAP) and Standalone, with a mixer and multiple outputs. Macros for DAW automation come later, on a fixed bank of host parameters reserved from the first build.

### The next instruments

The owner's queue (2026-12-25), each a close clone and each a rack instrument from the start:

| Order | Instrument | Copies | Panel style |
|---|---|---|---|
| 1 | Mini Pops 7 | Korg Mini Pops 7 (Behringer version) | [minipops7/design.md](minipops7/design.md) |
| 3 | [BMX](bmx/design.md) | Oberheim DMX | pads with a sample-playing voice each |
| 2 | [LmDrum](lmdrum/design.md) | LinnDrum | pads with a sample-playing voice each |
| 4 | [RD-78](rd78/design.md) | Roland CR-78 | 16 step keys, preset rhythms |
| 5 | [RD-6](rd6/design.md) | Roland TR-606 | 16 step keys |
| 6 | [RD-8](rd8/design.md) | Roland TR-808 | 16 step keys, a control strip per voice |
| 7 | [RD-9](rd9/design.md) | Roland TR-909 | 16 step keys, a control strip per voice |
| 8 | [Pro-1](pro1/design.md) | Sequential Pro-One | knobs and slide switches, 15 sockets |
| 9 | [1601](seq1601/design.md) | ARP 1601 | 16 sliders, three gate busses, two quantizers, sockets; no sound of its own |
| 10 | [BQ-10](bq10/design.md) | Korg SQ-10 | three rows of eight knobs, slide switches, 24 sockets, no sound of its own |
| 11 | [SY-1](sy1/design.md) | Pearl Syncussion | two identical halves of eight faders, a mode knob and levers; 8 sockets |
| 12 | [RS-9](rs9/design.md) | the RD-9's sequencer | 10 tracks, each with trigger and accent sockets, 16 step keys; no sound of its own. In the rack its cables play the SDS-3 and the Syncussion |
| 13 | [MonoPoly](monopoly/design.md) | Korg Mono/Poly | four oscillators, knobs and slide switches |
| 14 | [TD-3 and TD-3-MO](td3/design.md) | Roland TB-303 | one engine, sequencer and panel for two machines: one oscillator, a ringing filter, a pattern sequencer with accent and slide; 5 and 13 sockets |
| 15 | [Grind](grind/design.md) | Behringer Grind | a digital oscillator with 28 models in three banks, knobs and toggle switches, 34 sockets, the Mother-32's kind of sequencer with an arpeggiator |
| 16 | [Volca Sample](volcasample/design.md) | Korg volca sample | ten parts playing samples, eleven knobs a part that can be recorded step by step, 16 step keys, 10 sequences and 6 songs; 3 sockets |
| 17 | [Boom Chick](boomchick/design.md) | Cre8audio Boom Chick | 29 knobs, 16 step keys, 18 sockets; five analogue voices on six tracks, each track with its own length and speed |
| 18 | [SQ-1](sq1/design.md) | Korg SQ-1 (MK2) | two rows of eight knobs and eight lit keys, a mode knob with eight positions, sockets for two voltages, two gates and sync; no sound of its own |
| 19 | Volca Beats, Volca Bass, Volca Keys, Volca FM, Volca Kick, Volca Nubass, Volca Drum, Volca Modular (design docs to be written with each) | the rest of the Korg volca range | sixteen touch keys and the Volca Sample's strip under them |
| 20 | [OXI ONE MKII](oxione/design.md) | OXI ONE MKII | a 16 by 8 grid of lit pads, a small screen, four turning knobs that press; eight sequencers in nine modes; no sound of its own |
| 21 | [TB-303](tb303/design.md) | Roland TB-303 | the TD-3's sequencer and keys with a voice from the original's circuit, on the original's own panel |
| 22 | [SQ-64](sq64/design.md) | Korg SQ-64 | four rows of sixteen lit keys, six knobs, a small screen; three melody tracks and sixteen drum tracks; no sound of its own |
| 23 | MC-202 (design in [docs/mc202/design.md](mc202/design.md)) | Roland MC-202 MicroComposer | faders, small slide switches, a two-octave row of small keys that also write the notes, a small display; ten sockets |
| 24 | [Drumtraks](drumtraks/design.md) | Sequential Circuits Drumtraks, Model 400 | thirteen drum keys, two menus of lamps, a number pad, two red displays of two digits, four knobs; patterns recorded as they are played, songs; no sockets |
| 25 | [SP-12](sp12/design.md) | E-mu Systems SP-12 | eight sliders over eight play keys, a display of two lines of sixteen characters, a number pad, rows of function keys; samples of the player's own, through its input or from files; no sockets |

The drum machines have a drum sequencer with 16 step keys, patterns and songs, and the SDS-3's, still to come, will use it too. That sequencer is one shared part in omega-core with a panel layout per product, never one written per product. Its core is `omega-core/Sequencer/DrumSequencer.h`: 32 patterns (16 keys, A and B) of up to 64 steps and 24 voices, accents, a pattern change that waits for the bar line, and a place on the host's timeline. `omega-core/Sequencer/DrumPlayer.h` plays it: the host, MIDI clock, a sync jack or its own tempo, with swing and recording by hand. Songs and steps left out are in it since the Volca Sample. The Boom Chick, whose tracks each run by themselves, brings a second shared one, `TrackSequencer` ([design-plugin-family.md](design-plugin-family.md), "Tracks that run by themselves"). The Drumtraks and the SP-12 have no steps at all, and sequencers of their own ([design-plugin-family.md](design-plugin-family.md), "The Drumtraks", "The SP-12").

Numbers 1 to 17 are written; number 18 was begun on 2026-12-30, and number 19 was asked for that day.

## Unscheduled ideas

- 🔵 **mu products in the rack, and the rack merged with mu-Tronic.** The owner's direction, not started: see [rack/design.md](rack/design.md), "Owner decisions".
