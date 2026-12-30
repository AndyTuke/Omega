# Omega Volca Nubass: design

A bass machine with a vacuum tube oscillator and a sequencer of up to 64 steps, after the Korg volca nubass. Laid out from the owner's picture of the front and built from what the maker publishes about it; no photo, manual, firmware or Korg sound is in this repository.

## Status

First version, 30 December 2026: sound, sequencer, panel, fifteen presets and its place in the rack. Waiting for the owner to look and listen.

## Behaviour

- **Oscillator:** a saw or a square through one half of the valve. PITCH moves it an octave either way.
- **Sub-oscillator:** an octave down, through the other half. SATURATION is how hard it drives it, LEVEL how much is heard.
- **The valve** (`TubeStage.h`) is a triode worked out sample by sample from Koren's published equations, so it bends one half of a wave before the other and gives way when pushed. It glows with the sound.
- **Filter:** a four-stage diode ladder with CUTOFF and PEAK. ATTACK, DECAY and EG INT open it; SUSTAIN holds it open while a key is down. The key opens the amplifier.
- **LFO:** triangle or square, to loudness, pitch and cutoff, any of them; LFO SYNC starts it with every note. With FUNC lit, ATTACK is LFO RATE, EG INT is LFO INT and TEMPO is SWING.
- **Overdrive:** DRIVE and TONE, after the amplifier.
- **Marks of a step:** TRANSPOSE lifts it one octave or two, ACCENTS stresses it half or in full (ACCENT says by how much), SLIDES glides into the next note quickly or slowly. A step's key goes round none, the first (lit) and the second (blinking). With FUNC each is set by chance.
- **Sequences:** sixteen, each with 1 to 64 steps (the original has 16). Eleven knobs can be recorded on every step. LENGTH, DOUBLE and the page keys are ours, on the bare strip under the keys. SHIFT moves everything a step earlier or later. A right-click on a sequence after MEMORY chains up to it.
- **Sockets:** SYNC IN, SYNC OUT and PHONES, a pulse every second step (or every step, from the display's menu).

### What two hands do on the original

As on the [Volca Sample](../volcasample/design.md): FUNC is clicked on for one press, or a button right-clicked; a right-click on a step holds it, and the knobs are for that step until it is right-clicked again.

## Decisions

| Date | What | Decided |
|---|---|---|
| 2026-12-30 | 64 steps with motion (owner) | As on every device of the range |
| 2026-12-30 | Which knobs are recorded | All but TEMPO, SWING, DRIVE, TONE and VOLUME |
| 2026-12-30 | What no publication says | The envelope's and the LFO's times at the ends of their knobs, how far each moves the cutoff, how hard the valve is worked and how long the two slides last are judgements. A recording of a real unit would settle them |
