# Omega 1601: design

A sixteen-step sequencer after the Behringer 1601, itself after the ARP 1601 (1976). Built from the maker's printed guide and the owner's picture of the front; no circuit diagram, manual or photo is in this repository. It makes no sound of its own.

## What it sends

- **Notes**: row A on MIDI channel 1, row B on channel 2. A step sounds when it is on GATE BUS 1. The slider's voltage is the pitch, 0 V being note 36.
- **Voltages**, from its sockets to other instruments in Omega Rack: both rows, straight and quantized; the three gate busses; the clock; POSITION 1.

## Our decisions

| What | Decided |
|---|---|
| SYNC SOURCE | INT is its own clock. USB is the song, four steps to a beat, always on the step the song's position gives. MIDI is MIDI clock. TRIG is pulses at SYNC IN |
| Stopping | Gates let go, so no note hangs |
| Quantizers | A slider's 5 V becomes two octaves in semitones. What is at CV INPUT is added after, so it transposes |
| GATE BUS 3 | Its switch passes a step over, does nothing, or goes back to the first. With the song the order is worked out from the song's position, so it is the same wherever the song starts |
| RANDOM | The same step at the same place in the song every time |
| CLOCK FM | Up to two octaves faster |
| A step reset by its own cable | Notes wait four samples before they are sent, so the step that only existed to reset sends none |

## Panel

`Seq1601Editor.cpp` holds every place in the picture's pixels and prints the panel in code. Sliders are the family's slim faders; their lit caps follow the step playing. Add no socket the picture has not got.

## Tests

`EngineTests.cpp` (order, busses, skip and reset, clock sources, song position, quantizers, sockets) and `ProcessorTests.cpp` (notes and channels, nothing left hanging, song position, saving, nothing overlapping).
