# Omega

Five Windows plugins modelled on hardware instruments, four of them Moog's semi-modulars, and **Omega Rack** to play them together. Each instrument has a full patch bay you can drag cables around, factory presets based on the example patches in the instrument's manual, and a sequencer that follows your DAW's transport (the SDS-3 has no sequencer: play it from MIDI, or from another instrument's triggers in the rack).

| Plugin | Modelled on | What it is |
|---|---|---|
| **Omega DFAM** | DFAM | 8-step analogue percussion synth: two VCOs, noise, a ladder filter and decay envelopes, with a pitch row and a velocity row in the sequencer |
| **Omega Mother-32** | Mother-32 | Semi-modular mono synth with a 32-step sequencer, playable from a MIDI keyboard |
| **Omega Subharmonicon** | Subharmonicon | Polyrhythmic synth: two VCOs, each with two subharmonics, driven by two 4-step sequencers and four rhythm generators |
| **Omega Labyrinth** | Labyrinth | Generative sequencer synth: two parallel voices driven by two sequencers that mutate as they play |
| **Omega SDS-3** | Behringer SDS-3, after the Simmons SDS-3 | Four-channel analogue drum synth: tone, noise, pitch bend and impact click per channel, with a shared LFO and drum runs that step down in pitch |
| **Omega Rack** | (all of them) | Up to eight of the instruments above in one window, patched together with cables, with a mixer; in a DAW each channel can go to its own output |

Each one comes as a **VST3**, a **CLAP** and a **Standalone** app (no DAW needed).

> Omega is an unofficial fan project. It is not made by, endorsed by or connected with Moog Music Inc., Simmons or Behringer. DFAM, Mother-32, Subharmonicon, Labyrinth and Moog are trademarks of Moog Music Inc.; Simmons, SDS-3 and Behringer belong to their owners. All are used here only to say which instrument each plugin is modelled on.

## Download and install

1. Open the [latest release](https://github.com/AndyTuke/Omega/releases/latest) and download the zip for each plugin you want.
2. Unzip it, then copy:
   - the `.vst3` folder into `C:\Program Files\Common Files\VST3`
   - the `.clap` file into `C:\Program Files\Common Files\CLAP`
3. Rescan plugins in your DAW. They appear under **Transwarp Development Project**.

The **Standalone** `.exe` runs from anywhere. On first launch open **Options > Audio/MIDI Settings**, pick your audio output and tick your MIDI keyboard. In the Standalone app the sequencer always runs from the panel's own TEMPO clock.

Windows 64-bit only. The plugins are not code-signed, so Windows SmartScreen may warn the first time you run a Standalone app: choose **More info > Run anyway**.

## Using them

- **In a DAW** the sequencer follows the transport: press play and it runs in time with the project. Turn **HOST SYNC** off to run it from the panel's TEMPO knob instead. MIDI clock from another device also works.
- **Patch cables**: drag from one jack to another to patch. Drag a plug to move it; right-click it to change the cable's colour or unplug it.
- **Presets**: the bar at the top loads the factory presets and saves your own.
- **Omega Rack**: click a name on the ADD DEVICE row to load an instrument, then patch between instruments as within one. In a DAW, turn on the plugin's extra outputs and click **OWN OUT** on a mixer channel to give that instrument its own track.
- The version is shown top-right on every panel (`v<major>.<minor>.0.<build>`, for example v1.0.0.12). Quote it when reporting a problem.

## Manuals

Omega follows the hardware closely, so the original owner's manuals are the best guide to what every knob and jack does. They are free to download from each instrument's page on Moog's site:

- [DFAM](https://www.moogmusic.com/synthesizers/dfam/)
- [Mother-32](https://www.moogmusic.com/synthesizers/mother-32/)
- [Subharmonicon](https://www.moogmusic.com/synthesizers/subharmonicon/)
- [Labyrinth](https://www.moogmusic.com/synthesizers/labyrinth/)
- [SDS-3, sold as the BDS-3](https://www.behringer.com/en/products/0718-ACA) (product page, on Behringer's site)

Omega Rack has its own user manual, in its zip.

What's new in each release: [docs/release-notes.md](docs/release-notes.md).

## Building from source (Windows x64)

1. Check out the JUCE tag named in `juce-version.txt` and set `JUCE_PATH` to it.
2. Clone with submodules: `git clone --recursive https://github.com/AndyTuke/Omega.git`
3. `cmake -B build`, then `cmake --build build --config Release`
4. `./scripts/package-release.ps1` makes the same zips as a release, in `dist/`.

See [CLAUDE.md](CLAUDE.md) for the development process, build rules and layout.

## Licence

Omega is free software under the GNU General Public License v3 ([LICENSE](LICENSE)). It is built with JUCE (used under AGPLv3) and the CLAP SDK; see [THIRD_PARTY_NOTICES.txt](THIRD_PARTY_NOTICES.txt).
