# Omega Volca Modular: design

A small modular synth with a sequencer of up to 64 steps, after the Korg volca modular. Laid out from the owner's picture of the front and built from what the maker publishes about it; no photo, manual, firmware or Korg sequence is in this repository.

## Status

First version, 30 December 2026: sound, patching, sequencer, panel, fifteen presets and its place in the rack. Waiting for the owner to look and listen.

## Behaviour

- **SOURCE:** two triangle oscillators, the modulator at RATIO (1:4 to 4:1) of the carrier, which it bends by MOD; FOLD turns the carrier's peaks back on themselves. FUNC with RATIO tunes both by 50 cents.
- **FUNCTIONS:** on the left attack, hold and release, on the right a rise and a fall whose balance is SHAPE and whose length is TIME. Each has its output, the same upside down, and a trigger as it ends. Its own end in its trigger makes the right one go round for ever.
- **DUAL LPG:** the more a gate is opened, the louder and the brighter; CUTOFF is how bright it gets.
- **WOGGLE:** at every trigger it takes a voltage, from pink noise unless something is patched to it, and holds it; the second output glides there.
- **Utility:** a plus and minus b times c. b is 5 V until something is patched to it.
- **SPLIT**, **CV-IN** and **SPACE OUT**, a small digital room.
- **The knob and the pin** beside it add up.
- **With no cable in:** the sequence plays SOURCE, which goes through the first gate, opened by the left envelope, to SPACE OUT and out. The thin lines on the panel show it.
- **The sequencer's pins:** the pitch, the gate, and every second, third and fourth gate. A voltage at the first pin moves the tempo by up to 20 beats a minute.
- **Keys:** a scale of fourteen, its tonic on the fourth key; each note can be tuned by up to 100 cents.
- **BOUNCE** plays the sequence there and then all the way back; **STOCH.** goes one on, two on, one back or stays, by chances drawn each time it is started.
- **RANDOMIZE:** the notes, the steps left out, or the tuning.
- **Sequences:** 1 to 64 steps (the original has 16), sixteen of them, which can be chained. Every knob but CLOCK, c and VOLUME can be recorded on every step. LENGTH, DOUBLE and the page keys are ours, on the slope under the lights.

### What two hands do on the original

- After SCALE, TONIC or MICROTUNING the keys choose until FUNC is pressed. While tuning, AMOUNT is for the key pressed last.
- A right-click on FUNC makes the keys the steps; a step that is right-clicked is held, and the clear knobs then set that step alone.

## Decisions

| Date | What | Decided |
|---|---|---|
| 2026-12-30 | 64 steps with motion (owner) | As on every device of the range |
| 2026-12-30 | Voltages | The family's, 5 V instead of 3.3 V and 0 V at middle C, so that it patches to everything in the rack |
| 2026-12-30 | How far apart the pins are | A little further than on the original, so that two plugs fit side by side |
| 2026-12-30 | SPLIT backwards, as a mixer | Not needed: cables in one pin add up |
| 2026-12-30 | FM | Goes through zero, so a note stays in tune however far it is bent |
| 2026-12-30 | BOUNCE | Twice as long as the sequence, the last step and the first played twice, so that it stays with the bars |
| 2026-12-30 | A cable put in the right envelope's trigger | Starts it once, or its own end could never set it going |
| 2026-12-30 | What no publication says | The ranges of the times and cutoffs, the shape of the folding and the size of the room are judgements. A recording of a real unit would settle them |
