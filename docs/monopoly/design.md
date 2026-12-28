# Omega MonoPoly: design

A four-oscillator synthesizer after the Behringer MonoPoly, itself after the Korg Mono/Poly (1981). Built from the maker's printed guide and the owner's picture of the front; no circuit diagram, manual, photo or recording is in this repository.

## Signal path

- **Oscillators:** four of `omega-core/Audio/SyncOscillator.h`, each with triangle, sawtooth, a pulse whose width is modulated (PWM) and one whose width is set (PW), an octave and a level. VCO 2 to 4 have a TUNE. DETUNE moves 1 and 3 up, 2 and 4 down.
- **Filter:** the family's four-stage ladder (`RingingLadder`), which whistles at full RESONANCE. One for all four oscillators.
- **Envelopes:** two of `AdsrEnvelope`, so a new note goes on from where the last one is. EG INTENSITY opens or closes the filter.
- **Modulation:** MG 1 (four shapes) by the wheel, PWM or FREQ MOD; MG 2 (triangle) for PWM and as the arpeggiator's clock.

## Keys (`Sequencer/KeyAssigner.h`)

| Mode | What it does |
|---|---|
| CHORD MEMORY | Pressed with keys held, it keeps them as the chord; every key then plays it, counted up from its lowest note |
| UNISON | All four on the last key |
| UNISON/SHARE | One key: four oscillators. Two: a pair each. Three or four: one each |
| POLY | Each key takes the next oscillator, so in the arpeggiator four different sounds go round |

There is one filter and one amplifier, so in POLY a released note is silenced by AUTO DAMP, or goes on until all keys are up or a new one is played.

## EFFECTS

SINGLE makes VCO 1 the master of the others; DOUBLE makes two pairs. SYNC starts slaves over with their master, X-MOD bends them by its wave, S & X does both. FREQ MOD bends the slaves by the filter's envelope or MG 1. While EFFECTS is on the keyboard shares out groups, not oscillators, so POLY is one voice in SINGLE and two in DOUBLE.

## Our decisions

| What | Decided |
|---|---|
| Song sync | Drives the arpeggiator only while the song plays. Two small switches under the plates, which the original does not have |
| Wheels | MIDI's pitch bend and modulation wheel, through the panel's WHEEL knobs. Full BEND is an octave, 4 octaves of the filter |
| TUNE | Twelve semitones each way |
| HIGH / LOW / OFF | LOW is 10 dB down |
| FULL | The arpeggio's three octaves, as the keyboard has |
| Sockets | The original's are at its back; here they are along the bottom edge, so the 1601, the BQ-10 and other instruments can play it by cable. CV IN takes the keys' place, with 0 V the low C (note 36). TRIG IN sounds all four oscillators. VCO and VCF add to the pitch and the filter, 1 V an octave. ARP steps the arpeggiator |
| Factory chord | A minor seventh, until the player stores another |
| Noise is as loud at every sample rate | Each random value is held longer at high rates (28 December 2026) |

## Panel

`MonoPolyEditor.cpp` holds every place, in the picture's pixels; `monopoly_face` in `tools/panel-art/render.py` is the blue plates, with the same map. Lettering is printed by the plugin. Add no socket or control the picture has not got, beyond the two song switches.

## Tests

`EngineTests.cpp` (14) and `ProcessorTests.cpp` (chord saved, silent on load, every preset heard, nothing overlapping). Note over note: 58 dB or more below the sound.
