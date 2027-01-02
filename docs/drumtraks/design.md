# Omega Drumtraks: design

A digital drum machine with its own recorder for patterns and songs, after the Sequential Circuits Drumtraks Model 400 (1983). The owner asked for it on 2027-01-01.

## Status

First version built 2027-01-01, panel and rack slot included; waiting for the owner to look at it and listen. Its channels come from the values in the service drawings and from the original's manual; its recordings are ours, and no genuine one has been measured.

## Decisions

| Date | What | Decided |
|---|---|---|
| 2027-01-01 | The recordings | Made by us in code. The original's memory chips, and sample sets taken from one, are never fetched or used |
| 2027-01-01 | No maker's logo, nothing taken from a photograph | The front is modelled and printed by us, with the "omega" mark in the gap on the left; the name is drawn in a broad-pen hand of our own |
| 2027-01-01 | No sockets | The rack's one cable output carries the mix. The original's six separate outputs are the plugin's, in a DAW (2027-01-02) |
| 2027-01-01 | The converter | Companding (mu-law), as the drawing has it; the service text calls it plain 8-bit |
| 2027-01-01 | The closed hi-hat's length | Follows the lengths measured on genuine ones (about 120 ms); the value on the drawing would make it far longer |
| 2027-01-01 | VOLUME and TUNING | Two knobs for thirteen drums, as on the original: they turn the drum pressed last. Each drum's two settings are parameters of their own, so a DAW can move them all |
| 2027-01-01 | Two keys at once with a mouse | A right click on a drum is the drum with ACCENT; a right click on an arrow is both arrows, which shows the memory left |
| 2027-01-01 | SLOWER and FASTER | Step the tempo through the original's table, and go on while held. In TEMPO CHANGE at a song's first step they set the song's own tempo |
| 2027-01-01 | The word TEMPO | A click on it chooses between the DAW's tempo and its own. Following the DAW, a song's tempo changes do nothing |
| 2027-01-01 | The cassette | SAVE saves a preset; LOAD says where presets are. Patterns and songs are the project's |
| 2027-01-01 | Presets | The six that come with it hold volumes, tunings and tempo, and leave patterns and songs alone. One you save holds your patterns and songs too |
| 2027-01-01 | What a project does not keep | The menu's place and a number half typed |
| 2027-01-01 | A new project | Has 16 patterns of our own, 00 to 15, and song 00 that plays some of them |
| 2027-01-01 | Loudness | Levelled by its own pattern, accents and all, at the family's -20 LUFS with no peak in the part that bends |

## Behaviour

### Sound (`Source/Audio`)

Thirteen recordings share six channels; on one channel, the last drum struck cuts off the one before, as one counter reads them both.

| Channel | Drums | After the converter |
|---|---|---|
| 1 | Bass | A filter that closes behind the blow, its opening set by TUNING too |
| 2 | Snare, rim | Two poles at 11.6 kHz |
| 3 | Tom 1, tom 2 | A filter that closes, as the bass drum's |
| 4 | Crash, ride | One gentle pole |
| 5 | Closed and open hi-hat | Two poles at 8.6 kHz; the closed one is the open one's recording, faded out |
| 6 | Claps, tambourine, cowbell, cabasa | One pole at 2 kHz |

TUNING has 16 steps and changes the speed the recording is read at. VOLUME has 16 steps; an accent adds about 3.4 dB at full volume, and more to a quiet drum. MIDI velocity takes the place of VOLUME.

Notes: 35 and 36 bass, 37 rim, 38 and 40 snare, 39 claps, 41 and 43 tom 1, 42 and 44 closed hi-hat, 45 and 47 tom 2, 46 open hi-hat, 49 crash, 51 ride, 54 tambourine, 56 cowbell, 58 and 69 cabasa. It sends no notes.

### Patterns and songs (`Source/Sequencer`)

- 99 patterns, 00 to 98, and 99 songs; number 99 is always empty. All share a memory as big as the original's, 3289 drum hits, or fewer where a hit carries its own volume and tuning.
- 24 ticks to the beat. A pattern has a time signature, a number of measures, error correct (the nearest place a hit moves to) and swing (50 to 70 %, in playback only).
- RECORD MODE records what is played on the keys or by MIDI, round and round, with the metronome. ERASE INSTRUMENT takes out a drum while its key is held.
- A song is up to 99 steps, each a pattern, a volume change or a tempo change.
- An empty pattern stops at once unless it is being recorded, as the original's manual has it.

### Panel (`Source/UI`)

`face-drumtraks` is modelled in Blender and measured on a photograph. `DrumtraksPrint` prints the words, `DrumtraksEditor` places the controls. Two displays of two digits, and 18 lamps for the two menus; all of it goes dark for a moment at the start of each pattern.

- **Separate outputs (plugin only, 2027-01-02, owner):** the six channels of the original's own separate outputs: bass, snare and rim, toms, cymbals, hi-hat, percussion. Off unless the bar above the panel says OUTPUTS: SEPARATE. How it works: [design-plugin-family.md](../design-plugin-family.md), "Separate outputs".
