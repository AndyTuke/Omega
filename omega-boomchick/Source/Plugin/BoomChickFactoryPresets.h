#pragma once

#include <Plugin/FactoryPreset.h>

#include <vector>

namespace omega::boomchick
{
// Our own drums and beats. What the tracks play is in BoomChickBeats.cpp, by these names; unlisted controls are at their first
// settings. fmPitch is in hertz, decays in seconds; waves: triangle, saw, square, noise, then the first three with noise.
inline const std::vector<omega::FactoryPreset>& factoryPresets()
{
    static const std::vector<omega::FactoryPreset> presets
    {
        { "Thunder And Tweet", { { "tempo", 118.0f }, { "kickDrive", 0.45f }, { "kickDecay", 0.25f }, { "drum1Pitch", 82.0f }, { "drum1Sweep", -0.4f }, { "drum2Pitch", 1250.0f }, { "drum2Sweep", 0.35f }, { "drum2FmDepth", 0.35f }, { "drum2FmPitch", 38.0f }, { "drum2Decay", 0.12f }, { "volume", 0.37f } }, {} },
        { "Five Against", { { "tempo", 126.0f }, { "kickDecay", 0.22f }, { "drum1Pitch", 146.0f }, { "drum1Shape", 0.35f }, { "drum1Decay", 0.2f }, { "drum2Pitch", 590.0f }, { "drum2FmPitch", 830.0f }, { "drum2FmDepth", 0.45f }, { "drum2Decay", 0.07f }, { "hatsPitch", 0.65f }, { "volume", 0.38f } }, {} },
        { "Low Ceiling", { { "tempo", 140.0f }, { "kickPitch", 38.0f }, { "kickDecay", 0.7f }, { "kickDrive", 0.55f }, { "snareTone", 0.3f }, { "snareNoiseDecay", 0.12f }, { "drum1Pitch", 58.0f }, { "drum1Decay", 0.6f }, { "drum1FmPitch", 5.0f }, { "drum1FmDepth", 0.35f }, { "drum2Pitch", 760.0f }, { "drum2Sweep", -0.8f }, { "drum2Decay", 0.3f }, { "volume", 0.35f } }, {} },
        { "Rubber Floor", { { "tempo", 124.0f }, { "kickPitch", 50.0f }, { "kickDrive", 0.3f }, { "drum1Pitch", 65.0f }, { "drum1Shape", 0.5f }, { "drum1Decay", 0.16f }, { "drum1Sweep", -0.12f }, { "drum2Pitch", 420.0f }, { "drum2FmDepth", 0.5f }, { "drum2FmPitch", 210.0f }, { "openLength", 0.07f }, { "hatsDecay", 0.02f }, { "volume", 0.41f } }, {} },
        { "Marching Ants", { { "tempo", 110.0f }, { "kickDrive", 0.1f }, { "snareTone", 0.45f }, { "snareNoiseDecay", 0.045f }, { "snareLevel", 0.6f }, { "drum1Pitch", 120.0f }, { "drum1Decay", 0.3f }, { "drum2Pitch", 880.0f }, { "drum2Decay", 0.03f }, { "drum2FmDepth", 0.0f }, { "volume", 0.43f } }, {} },
        { "Tin Opera", { { "tempo", 104.0f }, { "drum1Pitch", 98.0f }, { "drum1Decay", 0.4f }, { "drum2Pitch", 523.0f }, { "drum2FmPitch", 1465.0f }, { "drum2FmDepth", 0.55f }, { "drum2Decay", 0.35f }, { "drum2Shape", 0.0f }, { "drum2Level", 0.5f }, { "hatsPitch", 0.3f }, { "volume", 0.38f } }, {} },
        { "Slow Reptile", { { "tempo", 82.0f }, { "kickPitch", 46.0f }, { "kickDecay", 0.32f }, { "kickDrive", 0.35f }, { "snareTone", -0.35f }, { "snareNoiseDecay", 0.11f }, { "drum1Pitch", 73.0f }, { "drum1Decay", 0.5f }, { "drum1Wave", 1.0f }, { "drum1FmPitch", 7.0f }, { "drum1FmDepth", 0.4f }, { "drum2Pitch", 310.0f }, { "drum2FmDepth", 0.6f }, { "drum2FmPitch", 95.0f }, { "volume", 0.39f } }, {} },
        { "Pocket Jungle", { { "tempo", 168.0f }, { "kickPitch", 62.0f }, { "kickDecay", 0.12f }, { "snareTone", 0.2f }, { "snareNoise", 0.75f }, { "drum1Pitch", 55.0f }, { "drum1Decay", 0.55f }, { "drum1Shape", 0.2f }, { "drum2Pitch", 1400.0f }, { "drum2Sweep", -0.5f }, { "drum2Decay", 0.1f }, { "hatsDecay", 0.018f }, { "volume", 0.42f } }, {} },
        { "Orbiting", { { "tempo", 116.0f }, { "kickDecay", 0.26f }, { "drum1Pitch", 110.0f }, { "drum1Sweep", 0.4f }, { "drum1Decay", 0.45f }, { "drum2Pitch", 660.0f }, { "drum2FmPitch", 3.0f }, { "drum2FmDepth", 0.5f }, { "drum2Decay", 0.4f }, { "drum2Level", 0.42f }, { "volume", 0.42f } }, {} },
        { "Bent Toms", { { "tempo", 108.0f }, { "drum1Pitch", 90.0f }, { "drum1Sweep", -0.5f }, { "drum1Decay", 0.42f }, { "drum1FmDepth", 0.15f }, { "drum2Pitch", 190.0f }, { "drum2Sweep", -0.5f }, { "drum2Decay", 0.34f }, { "drum2FmDepth", 0.15f }, { "drum2Shape", 0.1f }, { "volume", 0.39f } }, {} },
        { "Broken Lift", { { "tempo", 132.0f }, { "kickDrive", 0.7f }, { "snareTone", 0.5f }, { "snareNoise", 0.9f }, { "drum1Pitch", 130.0f }, { "drum1Wave", 3.0f }, { "drum1FmPitch", 220.0f }, { "drum1FmDepth", 0.7f }, { "drum1Decay", 0.18f }, { "drum2Pitch", 330.0f }, { "drum2Sweep", 1.0f }, { "drum2Decay", 1.1f }, { "drum2Level", 0.4f }, { "volume", 0.34f } }, {} },
        { "Siren Street", { { "tempo", 128.0f }, { "kickDecay", 0.24f }, { "drum1Pitch", 440.0f }, { "drum1Wave", 2.0f }, { "drum1FmPitch", 4.2f }, { "drum1FmDepth", 0.38f }, { "drum1Decay", 1.6f }, { "drum1Level", 0.36f }, { "drum1Sweep", 0.0f }, { "drum2Pitch", 240.0f }, { "drum2FmPitch", 520.0f }, { "drum2FmDepth", 0.4f }, { "volume", 0.43f } }, {} },
        { "Woodpecker", { { "tempo", 100.0f }, { "kickPitch", 58.0f }, { "drum1Pitch", 620.0f }, { "drum1Decay", 0.025f }, { "drum1Sweep", -0.2f }, { "drum2Pitch", 1050.0f }, { "drum2Decay", 0.022f }, { "drum2FmDepth", 0.2f }, { "hatsFilter", 9000.0f }, { "volume", 0.47f } }, {} },
        { "Deep Diver", { { "tempo", 72.0f }, { "kickPitch", 34.0f }, { "kickDecay", 1.0f }, { "kickDrive", 0.25f }, { "snareTone", -0.6f }, { "snareNoiseDecay", 0.3f }, { "drum1Pitch", 164.0f }, { "drum1FmPitch", 2.0f }, { "drum1FmDepth", 0.3f }, { "drum1Decay", 1.0f }, { "drum2Pitch", 980.0f }, { "drum2Sweep", 0.6f }, { "drum2Decay", 0.6f }, { "drum2Level", 0.3f }, { "volume", 0.38f } }, {} },
        { "Fast Train", { { "tempo", 152.0f }, { "kickDecay", 0.14f }, { "snareTone", 0.6f }, { "snareNoiseDecay", 0.03f }, { "snareLevel", 0.55f }, { "drum1Pitch", 100.0f }, { "drum1Decay", 0.1f }, { "drum2Pitch", 2100.0f }, { "drum2Wave", 5.0f }, { "drum2FmPitch", 60.0f }, { "drum2FmDepth", 0.6f }, { "drum2Decay", 0.08f }, { "volume", 0.44f } }, {} },
        { "Glass Marbles", { { "tempo", 96.0f }, { "kickDrive", 0.0f }, { "kickDecay", 0.2f }, { "snareTone", 0.15f }, { "snareLevel", 0.55f }, { "drum1Pitch", 784.0f }, { "drum1FmPitch", 2210.0f }, { "drum1FmDepth", 0.35f }, { "drum1Decay", 0.3f }, { "drum1Sweep", 0.0f }, { "drum1Level", 0.45f }, { "drum2Pitch", 1175.0f }, { "drum2FmPitch", 3300.0f }, { "drum2FmDepth", 0.35f }, { "drum2Decay", 0.22f }, { "drum2Shape", 0.0f }, { "drum2Level", 0.42f }, { "volume", 0.48f } }, {} },
    };
    return presets;
}
} // namespace omega::boomchick
