# Omega SY-1: design

Two channels of analogue percussion after the Behringer Syncussion SY-1, itself after the Pearl Syncussion (1979). Built from the maker's printed guide, the owner's picture of the front, published notes by builders of clones, and measurements of recordings of the original. No circuit diagram, manual, photo or recording is in this repository.

## One channel

| OSC MODE | What sounds |
|---|---|
| A | One oscillator |
| B | The second oscillator bends the first's pitch: bells and metal |
| C | Both, side by side |
| D | Both, the first swept by how hard the hit was |
| E | As B, with noise |
| F | Noise alone |

They run through a low-pass filter (WIDTH) and an amplifier that falls away over DECAY.

## Measured on recordings of the original

| What | Found, and built in |
|---|---|
| Oscillators | Triangles |
| Sweep | A capacitor draining through a diode: it falls fast, then stops dead at the note. In a recorded kick, 2.7 octaves over about 130 ms, time constant 73 ms. Full RANGE is 3 octaves |
| Second oscillator | 1.187 times the first (1.57 in mode E); in B it bends the first by about its own pitch |
| DECAY | Time to fall 26 dB: 6 ms to 2.5 s |
| LFO | 0.4 to 50 Hz, DEPTH squared up to 2 octaves |

By octave and moment the engine is 4 to 6 dB from the recorded percussion, tom and snare. The recorded kick (8 dB) has a longer tail than any one setting gives, and the open hat (14 dB) was thinned out by its recordist.

## Our decisions

| What | Decided |
|---|---|
| MIDI notes | DRUMS: 36 strikes channel 1, 38 channel 2, other notes one or the other. PITCH: notes 21 to 84 play tunes, MIDI channel 2 on channel 2, all others on 1. The lever under the frames is ours; the original's setting is made as it is switched on |
| Controllers | 80 and 81 move the two DECAYs, as the guide has it |
| Retriggers | A hit over a sounding one starts from where the sound is, over 2 ms, so it does not click |
| Volume | None on the original beyond the two OUTPUT faders, so none here |

## Panel

`Sy1Editor.cpp` holds every place in the picture's pixels and prints the panel in code. The steel levers are `steel_lever` in `tools/panel-art/render.py`, shared through `SlideSwitch::setLever`. Add no socket or control the picture has not got, beyond the MIDI NOTES lever.

## Tests

`EngineTests.cpp` (decay times, sweep, modes, LFO, sample and hold, notes, sockets, clicks, random settings) and `ProcessorTests.cpp` (both ways with notes, controllers, TRIG, saving, presets, nothing overlapping).
