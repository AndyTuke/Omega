# SDS-3: design document

The living design for this product; **kept current as the product is built** (owner rule). Written in Omega's own words from the owner's photo of the front panel and the maker's public product page (linked from [../reference/README.md](../reference/README.md)). No manual or circuit was used, so some behaviour is our own reading: it is marked **(ours)**.

## Status

| Area | State |
|---|---|
| Engine | Built and unit-tested 2026-12-25: `omega-sds3/Source/Audio`. Not yet heard by the owner |
| Panel | Built 2026-12-25 from the owner's photo: `Source/UI/Sds3Editor`. First Omega panel with coloured printing and faders |
| Rack | Loads in Omega Rack as `sds3` |
| Presets | Eight of our own, named for the sounds this kind of synth was sold on |
| Sequencer | None, as on the hardware. The owner wants one made (2026-12-25); to be designed |

## Behaviour

- **Four identical channels.** Each is an oscillator and noise, blended by the noise / tone knob, opened by one decay, with a pitch bend and an impact click.
- **PITCH** runs from 15 Hz to 30 kHz (the maker says below 20 Hz to over 30 kHz). The oscillator is a triangle worn towards a sine **(ours)**. OVERALL PITCH moves all four by up to two octaves either way **(ours)**; the PITCH PEDAL jack adds one octave per volt **(ours)**.
- **Noise** passes through a low-pass filter four octaves above the pitch, so pitch, bend and the effects shape noise as they do the tone **(ours)**.
- **DECAY TIME** is 50 ms to 7 s (the maker's figures), measured as the fall to 40 dB down. Attack is 1 ms.
- **BEND LEVEL** starts the pitch up to four octaves away **(ours)** and lets it settle over about two fifths of the decay time **(ours)**: "down" starts high and falls into the pitch, "up" starts low and rises.
- **IMPACT CLICK** adds a tick that drops from about 3 kHz in a few milliseconds **(ours)**, louder on a harder hit.
- **EFFECT RANGE** is how far the effects move a channel's pitch: up to four octaves either way, slowly at first over the knob's travel **(ours)**.
- **LFO:** SLOW is 0.1 to 20 Hz, FAST 20 Hz to 4.3 kHz (the maker's figures), square or sine. It runs freely; a hit does not restart it **(ours)**. It reaches a channel when both that channel's LFO switch and the master one are on.
- **RUN** is a sample and hold (the maker: "taking a new sample each time its channel is triggered"): each hit on that channel holds a new random pitch.
- **RUN TIME** and its switch: with the switch on, the pitch slides to the new value over RUN TIME (10 ms to 3 s) instead of jumping **(ours)**. The maker says only that run time is a separate effect.
- **MIC jacks and MIC SENS.** Anything at a MIC jack plays its channel, by its loudest point over the first millisecond: a drum microphone's signal or another instrument's trigger. A 5 V trigger plays at full with the knob at its middle. The MIC OUT jack carries the signal after the sensitivity knob.
- **MIDI** (the hardware's note map is not published, so **ours**): every note plays something. C, C#, D and D# in any octave are channels 1 to 4, and so on up. Velocity sets loudness. The sustain pedal is the hardware's DECAY KILL footswitch: while down, every drum stops short.
- **HIT buttons:** ours, one per channel, to play it from the panel. The hardware has none.

## Jacks

Per channel: MIC OUT, CHANNEL OUT (after its level fader), MIC IN. Shared: MIX OUT, PITCH PEDAL in, and MIDI IN (the host's). DECAY KILL is on the hardware's back panel and is MIDI only here.

## Smoothness

Built to the shared lessons from the first version: phases run on through a hit, envelope corners are rounded, knobs glide, switches crossfade, and a new RUN value takes at least a millisecond. A hit over a sounding drum measures -46.6 dB; every knob and switch thrown on a sounding drum is under -46 dB (`omega-sds3-tests`).

## Decisions

| Date | Decision | Why |
|---|---|---|
| 2026-12-25 | Built as an ordinary instrument, VST3, CLAP and Standalone, and in the rack | Owner: it should slot into the rack with the Moog clones |
| 2026-12-25 | Panel stretched to Omega's 1500 x 640 | Every instrument shares one panel size, which the rack relies on |
| 2026-12-25 | HIT buttons added | With no sequencer it could not be tried without a keyboard or a cable |

## Not modelled

Component tolerance and drift, the back panel's larger sockets, USB, voice priority, and the power supply.
