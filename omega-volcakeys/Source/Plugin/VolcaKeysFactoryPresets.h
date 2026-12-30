#pragma once

#include <Plugin/FactoryPreset.h>

#include <vector>

namespace omega::volcakeys
{
// Our own chords and lines. What they play is in VolcaKeysLines.cpp, by these names; unlisted controls are at their first settings.
// voice: 0 poly, 1 unison, 2 octave, 3 fifth, 4 unison ring, 5 poly ring. octave: 2 is 8'. lfoWave: 0 saw, 1 triangle, 2 square.
inline const std::vector<omega::FactoryPreset>& factoryPresets()
{
    static const std::vector<omega::FactoryPreset> presets
    {
        { "Paper Lantern", { { "tempo", 96.0f }, { "detune", 0.35f }, { "cutoff", 0.5f }, { "attack", 0.55f }, { "decay", 0.65f }, { "sustain", 0.8f }, { "cutoffEg", 0.1f }, { "delayTime", 0.75f }, { "feedback", 0.35f }, { "lfoRate", 0.3f }, { "lfoCutoff", 0.06f }, { "volume", 0.44f } }, {} },
        { "Stab City", { { "tempo", 124.0f }, { "tempoDelay", 1.0f }, { "delayTime", 0.8f }, { "feedback", 0.4f }, { "detune", 0.3f }, { "cutoff", 0.5f }, { "peak", 0.45f }, { "cutoffEg", 0.35f }, { "decay", 0.4f }, { "sustain", 0.25f }, { "volume", 0.69f } }, {} },
        { "Fat Controller", { { "tempo", 126.0f }, { "voice", 1.0f }, { "octave", 1.0f }, { "detune", 0.42f }, { "cutoff", 0.55f }, { "peak", 0.4f }, { "cutoffEg", 0.25f }, { "decay", 0.42f }, { "sustain", 0.4f }, { "volume", 0.70f } }, {} },
        { "Two Storeys", { { "tempo", 112.0f }, { "voice", 2.0f }, { "detune", 0.3f }, { "portamento", 0.25f }, { "cutoff", 0.58f }, { "cutoffEg", 0.2f }, { "decay", 0.5f }, { "sustain", 0.5f }, { "tempoDelay", 1.0f }, { "delayTime", 0.8f }, { "feedback", 0.4f }, { "volume", 0.51f } }, {} },
        { "Perfect Stranger", { { "tempo", 120.0f }, { "voice", 3.0f }, { "octave", 1.0f }, { "detune", 0.25f }, { "cutoff", 0.5f }, { "peak", 0.6f }, { "cutoffEg", 0.3f }, { "decay", 0.4f }, { "sustain", 0.4f }, { "volume", 0.68f } }, {} },
        { "Bell Foundry", { { "tempo", 92.0f }, { "voice", 4.0f }, { "octave", 3.0f }, { "detune", 0.9f }, { "cutoff", 0.85f }, { "peak", 0.1f }, { "cutoffEg", 0.1f }, { "decay", 0.72f }, { "sustain", 0.0f }, { "tempoDelay", 1.0f }, { "delayTime", 0.8f }, { "feedback", 0.5f }, { "volume", 0.60f } }, {} },
        { "Robot Choir", { { "tempo", 100.0f }, { "voice", 5.0f }, { "detune", 0.2f }, { "cutoff", 0.6f }, { "peak", 0.65f }, { "cutoffEg", 0.05f }, { "attack", 0.3f }, { "decay", 0.55f }, { "sustain", 0.8f }, { "volume", 0.46f } }, {} },
        { "Sunday Drive", { { "tempo", 104.0f }, { "detune", 0.22f }, { "cutoff", 0.62f }, { "peak", 0.2f }, { "cutoffEg", 0.15f }, { "decay", 0.5f }, { "sustain", 0.6f }, { "lfoPitch", 0.06f }, { "lfoRate", 0.65f }, { "delayTime", 0.35f }, { "feedback", 0.25f }, { "volume", 0.50f } }, {} },
        { "Glass Stairs", { { "tempo", 118.0f }, { "voice", 2.0f }, { "octave", 3.0f }, { "detune", 0.15f }, { "cutoff", 0.55f }, { "peak", 0.3f }, { "cutoffEg", 0.3f }, { "decay", 0.35f }, { "sustain", 0.0f }, { "delayTime", 0.6f }, { "feedback", 0.6f }, { "volume", 0.74f } }, {} },
        { "Slow Tram", { { "tempo", 72.0f }, { "octave", 1.0f }, { "detune", 0.45f }, { "portamento", 0.6f }, { "cutoff", 0.55f }, { "attack", 0.5f }, { "decay", 0.7f }, { "sustain", 0.9f }, { "lfoCutoff", 0.15f }, { "lfoRate", 0.15f }, { "cutoffEg", 0.05f }, { "volume", 0.46f } }, {} },
        { "Siren Song", { { "tempo", 100.0f }, { "voice", 1.0f }, { "octave", 3.0f }, { "detune", 0.3f }, { "lfoPitch", 0.5f }, { "lfoRate", 0.4f }, { "cutoff", 0.7f }, { "attack", 0.35f }, { "decay", 0.6f }, { "sustain", 0.9f }, { "delayTime", 0.8f }, { "feedback", 0.6f }, { "volume", 0.33f } }, {} },
        { "Penny Whistle", { { "tempo", 108.0f }, { "voice", 1.0f }, { "octave", 4.0f }, { "detune", 0.08f }, { "portamento", 0.12f }, { "cutoff", 0.55f }, { "peak", 0.0f }, { "cutoffEg", 0.05f }, { "attack", 0.25f }, { "decay", 0.35f }, { "sustain", 0.8f }, { "lfoPitch", 0.1f }, { "lfoRate", 0.7f }, { "delayTime", 0.55f }, { "feedback", 0.3f }, { "volume", 0.61f } }, {} },
        { "Dub Office", { { "tempo", 140.0f }, { "tempoDelay", 1.0f }, { "delayTime", 0.8f }, { "feedback", 0.45f }, { "detune", 0.2f }, { "cutoff", 0.45f }, { "peak", 0.5f }, { "cutoffEg", 0.3f }, { "decay", 0.5f }, { "sustain", 0.1f }, { "volume", 0.81f } }, {} },
        { "Night Shift", { { "tempo", 128.0f }, { "voice", 1.0f }, { "octave", 1.0f }, { "detune", 0.25f }, { "cutoff", 0.45f }, { "peak", 0.7f }, { "cutoffEg", 0.3f }, { "decay", 0.42f }, { "sustain", 0.4f }, { "volume", 0.71f } }, {} },
        { "Marble Run", { { "tempo", 132.0f }, { "voice", 3.0f }, { "octave", 2.0f }, { "detune", 0.12f }, { "cutoff", 0.5f }, { "peak", 0.4f }, { "cutoffEg", 0.35f }, { "decay", 0.5f }, { "sustain", 0.4f }, { "tempoDelay", 1.0f }, { "delayTime", 0.6f }, { "feedback", 0.45f }, { "volume", 0.53f } }, {} },
        { "Harbour Lights", { { "tempo", 84.0f }, { "detune", 0.38f }, { "cutoff", 0.58f }, { "attack", 0.4f }, { "decay", 0.62f }, { "sustain", 0.7f }, { "lfoWave", 1.0f }, { "lfoRate", 0.45f }, { "lfoCutoff", 0.08f }, { "delayTime", 0.7f }, { "feedback", 0.45f }, { "volume", 0.41f } }, {} },
    };
    return presets;
}
} // namespace omega::volcakeys
