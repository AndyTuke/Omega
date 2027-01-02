# SDS-3: design document

The living design for this product; **kept current as the product is built** (owner rule). Written in Omega's own words from the owner's photo of the front panel and the maker's public product page (linked from [../reference/README.md](../reference/README.md)). The sound follows the original Simmons SDS-3's circuit, read from the schematic that builders share on the electro-music.com forum (never committed here: the repository is public). Where neither the maker nor the circuit settles something, it is our own reading, marked **(ours)**.

## Status

| Area | State |
|---|---|
| Engine | Built and unit-tested 2026-12-25: `omega-sds3/Source/Audio`. Not yet heard by the owner |
| Panel | Built 2026-12-25 from the owner's photo: `Source/UI/Sds3Editor`. First Omega panel with coloured printing and faders |
| Rack | Loads in Omega Rack as `sds3` |
| Presets | Eight of our own, named for the sounds this kind of synth was sold on |
| Sequencer | None, as on the hardware. The owner wants one made (2026-12-25); to be designed |

## Behaviour

- **Four identical channels, with no oscillator in them.** Each is a four-stage transistor ladder filter fed with noise (`omega-core/Audio/RingingLadder.h`), then an amplifier. The amplifier's input rounds the peaks a little, which gives the tone a faint third harmonic.
- **NOISE / TONE** is the filter's feedback. At noise there is none: noise through a low-pass at the drum's pitch. From the middle up **(ours)** the filter rings, and at tone it is a near-sine with no noise at all, as on later originals. Between, the noise takes on the pitch.
- **PITCH** runs from 15 Hz to 30 kHz (the maker says below 20 Hz to over 30 kHz) and moves noise and tone alike. OVERALL PITCH moves all four by up to two octaves either way **(ours)**; the PITCH PEDAL jack adds one octave per volt **(ours)**. Noise is fed in harder at low pitches so it stays audible **(ours)**.
- **DECAY TIME** is a capacitor emptying. The maker's 50 ms to 7 s are one and a half time constants of the original's parts at both ends of the knob, so that is what the number means. The sound ends at about twice it, abruptly, because a transistor shuts off when little charge is left. The capacitor takes 5 ms to fill from empty.
- **A hit only tops the charge up.** A soft hit during a loud one's tail leaves the tail as it was. Harder hits are louder, bend further and click more, as one charge drives all three.
- **BEND LEVEL** is the same charge added to the pitch, so the bend lasts as long as the sound. "Down" starts up to four octaves high and falls. "Up" goes through the click's inverting amplifier, so it is stronger (up to six octaves low) and flattens out when that amplifier runs out of swing. The octave figures are **(ours)**; the ratio is the circuit's.
- **IMPACT CLICK** is not a separate sound. It kicks the pitch up by as much as six octaves **(ours)** at the hit, falling back with a 29 ms time constant.
- **EFFECT RANGE** is how far the effects move a channel's pitch, up to four octaves **(ours)**, slowly at first over the knob's travel **(ours)**.
- **LFO:** SLOW is 0.1 to 20 Hz, FAST 20 Hz to 4.3 kHz (the maker's figures), square or sine. The square only pushes the pitch up (the original has a diode there); the sine swings either side, half as far each way **(ours)**. It runs freely. It reaches a channel when both that channel's LFO switch and the master one are on.
- **RUN** is a drum run. The first hit on a RUN channel starts a voltage falling, and each hit until RUN TIME is up samples it, so a fill steps down in pitch, by EFFECT RANGE, to where the knobs are set. The first hit after that starts from the top. All channels share the one voltage, so a drum still sounding steps too. RUN TIME is 20 ms to 5 s, and its switch turns runs on or off for every channel.
- **MIC jacks and MIC SENS.** Anything at a MIC jack plays its channel, by its loudest point over the first millisecond: a drum microphone's signal or another instrument's trigger. A 5 V trigger plays at full with the knob at its middle. The MIC OUT jack carries the signal after the sensitivity knob.
- **MIDI** (the hardware's note map is not published, so **ours**): every note plays something. C, C#, D and D# in any octave are channels 1 to 4, and so on up. Velocity sets loudness. The sustain pedal is the hardware's DECAY KILL footswitch: while down, every drum stops short.
- **HIT buttons:** ours, one per channel, to play it from the panel. The hardware has none.
- **Separate outputs (plugin only, 2027-01-02, owner):** one for each of the four channels. Off unless the bar above the panel says OUTPUTS: SEPARATE. How it works: [design-plugin-family.md](../design-plugin-family.md), "Separate outputs".

## Jacks

Per channel: MIC OUT, CHANNEL OUT (after its level fader), MIC IN. Shared: MIX OUT, PITCH PEDAL in, and MIDI IN (the host's). DECAY KILL is on the hardware's back panel and is MIDI only here.

## Smoothness

Built to the shared lessons from the first version: phases run on through a hit, envelope corners are rounded, knobs glide, switches crossfade, and a new RUN value takes at least a millisecond. A hit over a sounding drum measures -65 dB; every knob and switch thrown on a sounding drum is under -50 dB (`omega-sds3-tests`).

## Decisions

| Date | Decision | Why |
|---|---|---|
| 2026-12-25 | Built as an ordinary instrument, VST3, CLAP and Standalone, and in the rack | Owner: it should slot into the rack with the Moog clones |
| 2026-12-25 | Panel stretched to Omega's 1500 x 640 | Every instrument shares one panel size, which the rack relies on |
| 2026-12-25 | Voice rebuilt on the original circuit, replacing a tone oscillator blended with filtered noise | Owner: use circuit diagrams to get the sound right |
| 2026-12-25 | Its own ladder filter, not the Moog instruments' `LadderFilter` | Played as an oscillator that one drifts up to 18% out of tune and does not ring at some pitches |
| 2026-12-25 | HIT buttons added | With no sequencer it could not be tried without a keyboard or a cable |
| 2026-12-28 | Noise is as loud at every sample rate | One new value per sample spread it 3.4 dB thinner at 96 kHz than at 44.1; each value is now held longer at high rates. Nothing changes at 44.1 or 48 kHz |

## Not modelled

Component tolerance and drift, the back panel's larger sockets, USB, voice priority, and the power supply.
