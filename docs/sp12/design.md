# Omega SP-12: design

A 12-bit sampling drum machine with its own recorder for segments and songs, after the E-mu Systems SP-12 (1985). The owner asked for it on 2027-01-01.

## Status

First version built 2027-01-01, panel and rack slot included, and through every check; waiting for the owner to look at it and listen. Its channels come from the values in the service drawings, its keys and screens from the original's manual. Its built-in recordings are ours, and no genuine machine has been measured.

## Decisions

| Date | What | Decided |
|---|---|---|
| 2027-01-01 | The recordings | The 24 built-in ones are made by us in code. The original's memory chips and disks, and sample sets taken from one, are never fetched or used |
| 2027-01-01 | The sample rate | 26,042 Hz, as the drawing's clock divides out (20 MHz by 3 by 256). The original's manual says 27,500, which that circuit cannot give |
| 2027-01-01 | No maker's logo, nothing taken from a photograph | The front is modelled and printed by us, with the "omega" mark at the top right, where there is room |
| 2027-01-01 | The display's colours | Dark dots on yellow-green, as in the photographs |
| 2027-01-01 | No sockets | The rack's one cable output carries the mix; in a DAW the eight channels have outputs of their own since 2027-01-02. Which of the eight channels a sound uses still matters, as each has its own filter |
| 2027-01-01 | Sound memory | 5 seconds in all, 2.5 for one sound, as the expanded original. One pool: the original's split in two halves is left out |
| 2027-01-01 | Cassette and disk | The project holds everything. LOAD SOUND# opens a file, CATALOG lists the sounds and their lengths; the rest of that menu says where things are kept |
| 2027-01-01 | Deleting or replacing | A sound can be copied or sampled over any place, built-in ones too. Deleting it brings the built-in one back |
| 2027-01-01 | Presets | The six that come with it are kits: the mixes with every level, tuning, decay and channel, the banks given over to one sound, and a tempo. Segments, songs, the player's own sounds with their trims and loops, and the set-up stay. Init is a new machine, as on the other devices: its segments and songs are the starting ones again, but the player's own sounds stay. A saved preset holds those too |
| 2027-01-01 | The sliders | Eight parameters that act only when they move, as what they set depends on the keys above them. Levels and tunings are the kit's, not parameters |
| 2027-01-01 | Sync | 1 its own tempo, 2 MIDI clock, 3 the DAW's song, 4 (a click) says there is no such input |
| 2027-01-01 | Two keys at once with a mouse | A right click on a play key is the key with TAP/REPEAT; a right click on RUN/STOP is RUN/STOP with RECORD/EDIT; ERASE stays down until clicked again |
| 2027-01-01 | Play keys that feel how hard | With dynamic buttons on, a click lower on the key is a harder blow |
| 2027-01-01 | RECORD with one hand | RECORD/EDIT clicked while it stands still waits for RUN/STOP |
| 2027-01-01 | A song's TRIGGER | There is no trigger socket, so the clicks are heard through METRONOME VOLUME |
| 2027-01-01 | Sampling in the rack | Not yet: the rack has no sound input, and SAMPLE says "No audio input" on the display, as in a DAW that gives it none. Files load there as anywhere. Whether the rack gets an input is the owner's call |
| 2027-01-01 | Tempo | A segment plays at the TEMPO parameter; a song keeps its own, with its changes. Following the DAW's song, the TEMPO key says that the DAW sets it |
| 2027-01-01 | A new project | Has 16 segments of our own, 00 to 15, and song 00 that plays some of them |

## Behaviour

### Sound (`Source/Audio`)

Every channel gets a new 12-bit value 26,042 times a second. Tuning skips or repeats values and smooths nothing, which is the grit of the original. Behind the converter a second one of 8 bits sets the level, renewed every 1.2 ms, so a decay runs in small steps.

| Channel | After the converter |
|---|---|
| 1, 2 | A filter that the blow throws wide open and that closes to 1.3 kHz |
| 3, 4, 5, 6 | Fixed filters, 3 dB down at 8.0, 9.7, 11.6 and 12.6 kHz |
| 7, 8 | Nothing: the steps are heard |

On one channel the last sound struck cuts off the one before.

- **Tune:** 16 places, 8 semitones down to 7 up; a user sound can also be moved an octave up or down.
- **Decay:** 16 places, in proportion to the sound's length; the top one leaves it whole. A sound has either a tuning or a decay on its slider.
- **Level:** 32 places, squared.
- **Mixes:** eight, each with every sound's level, and its tuning or decay.

**Sampling in** goes through a gain of 0, 20 or 40 dB with the SAMPLE GAIN knob, a filter that lets sound through to 12 kHz and is 44 dB down at 16 kHz, and 12 bits at the machine's rate. It starts when the sound passes the threshold, or when forced. The input is never heard in the output. A loaded file goes through the same rate and bits.

**Notes in:** 36 bass 1, 37 cowbell, 38 bass 2, 39 rim, 40 snare 1, 41 snare 2, 42 hi-hat 1, 43 electric snare 1, 44 hi-hat 2, 45 electric snare 2, 46 hi-hat 3, 47 tom 1, 48 tom 2, 49 claps 1, 50 tom 3, 51 claps 2, 52 tom 4, 53 electric tom 1, 54 ride 1, 55 electric tom 2, 56 ride 2, 57 electric tom 3, 58 crash, 59 electric tom 4, 60 to 67 user 1 to 8. With pitch keys on (set-up 22), 68 to 83 play the last sound at its 16 tunings. It sends no notes.

### Segments and songs (`Source/Sequencer`)

- 100 segments and 100 songs, 00 to 99, sharing 8000 hits.
- 96 ticks to the beat. A segment has a time signature, a length in measures, swing (50, 54, 58, 63, 67 or 71 %, in playback only) and is recorded through auto correct.
- RECORD/EDIT with a segment playing records the play keys and MIDI, round and round, over the metronome. ERASE takes out a sound while its key is down. STEP PROGRAM writes one place at a time.
- A song is a list of segments, repeats, sub-songs, tempo and mix changes and triggers.
- A hit whose tuning stands at the middle follows the mix; one played at another tuning keeps its own.

### Panel (`Source/UI`)

`face-sp12` is modelled in Blender and measured on a photograph. `Sp12Print` prints the words, `Sp12Editor` places the controls; the rows stand a little closer together than the original's. The display is the shared `CharacterScreen`. A sound file dropped on a play key goes to that sound, and anywhere else to user sound 1.

The Standalone app starts with its input muted, as JUCE does against howling; the bar at the top of its window lets it in.

- **Separate outputs (plugin only, 2027-01-02, owner):** the eight channels, each after its filter, as the original's own separate outputs. Off unless the bar above the panel says OUTPUTS: SEPARATE. How it works: [design-plugin-family.md](../design-plugin-family.md), "Separate outputs".
