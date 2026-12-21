# Omega

A family of Windows VST3 + CLAP synth and sequencer plugins built on JUCE, modelled on semi-modular hardware instruments: a percussion synth, a semi-modular mono synth and a generative sequencer synth.

## Building (Windows x64)

1. Check out the JUCE tag named in `juce-version.txt` and set `JUCE_PATH` to it.
2. Clone with submodules: `git clone --recursive https://github.com/AndyTuke/Omega.git`
3. `cmake -B build`, then `cmake --build build --config Debug`

See [CLAUDE.md](CLAUDE.md) for the development process, build rules and layout.
