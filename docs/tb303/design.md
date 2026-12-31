# Omega TB-303: design

A bass line synthesizer with a pattern sequencer, after the Roland TB-303 (1981). The owner asked for one "as close to the OG device as possible", its panel "a bit old and battered" with two stickers on it (2026-12-29), and later a third, "a bit damaged and stuck at an angle to the right of the volume knob", a fourth "somewhere" (2026-12-30) and a fifth, the headphones, between the name and VOLUME (2026-12-31).

## Status

First version built 2026-12-30, panel and rack slot included; waiting for the owner to look at it and listen. Its sound comes from the circuit's own values and Roland's adjustment figures; no recording of a genuine one has been measured.

## Decisions

| Date | What | Decided |
|---|---|---|
| 2026-12-29 | A third model, not a third copy | The sequencer, the engine around the voice and the key logic are the TD-3's (`omega::bassline`); the voice and the front are its own |
| 2026-12-30 | Do the TD-3 and TD-3-MO take the circuit's voice too? | Yes, the owner said. All three play `BassLineCircuit`, the TB-303 sample for sample as before; the first voice is gone |
| 2026-12-31 | The stickers | In every build and in the README's picture: the owner's decision, which replaces the one of 2026-12-29 to keep them on their own PC |
| 2026-12-29 | No maker's logo, nothing taken from a photograph | The front is modelled and printed by us |
| 2026-12-29 | The sockets and the WAVEFORM switch | They are on the original's back, so they stand on a strip of its back edge above the front, where its own arrows point |
| 2026-12-29 | SYNC IN | A cable in it is the clock, 24 pulses to a beat, as on the original. With none, a click on its name chooses between the TEMPO knob and the DAW's song, which it starts at |
| 2026-12-29 | COPY and PASTE | Ours, on FUNCTION and the G# and A# keys; the original has none and the panel says nothing of them |
| 2026-12-29 | Two keys at once | A mouse has one finger, so FUNCTION stays on until it is used, as on the TD-3 |

## Behaviour

### Voice (`omega-core/Audio/BassLineCircuit.h`)

| Part | From the circuit |
|---|---|
| Oscillator | Saw, or a square made from it by one transistor: wide on low notes (about 70 %), narrower going up (about 45 %), with its slow sag |
| Filter | A diode ladder whose first capacitor is about half the others' size, with the highpasses that stand in its loop. Half way up it rings with a period near 2 ms, as Roland's adjustment asks |
| Envelope of the filter | Falls to a tenth in 0.2 to 2.5 seconds. An accented note always takes the shortest |
| ENV MOD | Lifts the filter and also lowers where it settles, about 5 octaves at full and 0.9 at least |
| Accent | The envelope also goes to the loudness, and through the second half of the RESONANCE knob into a capacitor that lifts the filter. It has not emptied when the next accent comes, so a row of accents climbs |
| Loudness | Its own long envelope, gone after three to four seconds; about 4 ms go by before a note is heard, and it sounds 8 ms after its gate ends and falls away in as many |
| Slide | The pitch goes on through a resistor and a capacitor while the gate stays open |

Sockets: MIX IN and SYNC IN; CV, GATE, HEADPHONE and OUTPUT.

### Sequencer

The TD-3's ([docs/td3/design.md](../td3/design.md)): 64 patterns in four groups, up to 16 steps, straight or in triplets, seven tracks. A pattern is two lists, the notes and then the timing. TEMPO goes from 40 to 300. Checked key by key against Roland's manual on 2026-12-31.

### Panel (`Source/UI`)

`face-tb303` is modelled in Blender and measured on a photograph: worn silver paint, scratches, chips and dirt (`wear()` in `tools/panel-art/render.py`). `Tb303Print` prints the words, `Tb303Editor` places the controls.
