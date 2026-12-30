#pragma once

#include <Plugin/FactoryPreset.h>

#include <vector>

namespace omega::volcabeats
{
// Our own drums and beats. What the parts play is in VolcaBeatsBeats.cpp, by these names; unlisted controls are at their first settings.
inline const std::vector<omega::FactoryPreset>& factoryPresets()
{
    static const std::vector<omega::FactoryPreset> presets
    {
        { "Plain Speaking", { { "tempo", 118.0f }, { "volume", 0.43f } }, {} },
        { "Rolling Stock", { { "tempo", 124.0f }, { "kickDecay", 0.4f }, { "click", 0.6f }, { "openDecay", 0.35f }, { "p8Level", 0.45f }, { "volume", 0.42f } }, {} },
        { "Tin Roof Rain", { { "tempo", 96.0f }, { "kickPitch", 0.2f }, { "kickDecay", 0.6f }, { "grain", 0.35f }, { "snappy", 0.75f }, { "volume", 0.44f } }, {} },
        { "Slow Crash", { { "tempo", 84.0f }, { "kickPitch", 0.15f }, { "kickDecay", 0.7f }, { "snarePitch", 0.2f }, { "snareDecay", 0.6f }, { "p10Level", 0.7f }, { "volume", 0.43f } }, {} },
        { "Ladder Of Toms", { { "tempo", 132.0f }, { "hiPitch", 0.7f }, { "loPitch", 0.35f }, { "tomDecay", 0.55f }, { "kickDecay", 0.35f }, { "volume", 0.33f } }, {} },
        { "Machine Shop", { { "tempo", 130.0f }, { "click", 0.9f }, { "kickPitch", 0.5f }, { "kickDecay", 0.3f }, { "grain", 0.1f }, { "closedDecay", 0.2f }, { "snappy", 0.9f }, { "snarePitch", 0.7f }, { "volume", 0.38f } }, {} },
        { "Echo Chamber", { { "tempo", 90.0f }, { "p8Depth", 0.6f }, { "p8Time", 0.78f }, { "p7Depth", 0.45f }, { "p7Time", 0.84f }, { "p9Depth", 0.7f }, { "p9Time", 0.72f }, { "p9Speed", 0.3f }, { "kickDecay", 0.6f }, { "volume", 0.43f } }, {} },
        { "Quick Silver", { { "tempo", 170.0f }, { "kickPitch", 0.45f }, { "kickDecay", 0.3f }, { "click", 0.7f }, { "snarePitch", 0.65f }, { "snareDecay", 0.3f }, { "snappy", 0.8f }, { "closedDecay", 0.2f }, { "grain", 0.85f }, { "volume", 0.43f } }, {} },
        { "Long Way Down", { { "tempo", 140.0f }, { "kickPitch", 0.1f }, { "kickDecay", 0.95f }, { "snareDecay", 0.7f }, { "openDecay", 0.7f }, { "volume", 0.35f } }, {} },
        { "Cowbells At Noon", { { "tempo", 108.0f }, { "kickPitch", 0.4f }, { "p9Level", 0.7f }, { "tomDecay", 0.35f }, { "volume", 0.39f } }, {} },
        { "Glass Elevator", { { "tempo", 126.0f }, { "kickDecay", 0.45f }, { "click", 0.5f }, { "grain", 0.95f }, { "openDecay", 0.4f }, { "volume", 0.40f } }, {} },
        { "Half Asleep", { { "tempo", 76.0f }, { "kickPitch", 0.2f }, { "kickDecay", 0.65f }, { "snarePitch", 0.3f }, { "snappy", 0.45f }, { "grain", 0.45f }, { "hiPitch", 0.3f }, { "volume", 0.41f } }, {} },
        { "Seven Up", { { "tempo", 122.0f }, { "p9Level", 0.5f }, { "loPitch", 0.55f }, { "tomDecay", 0.3f }, { "volume", 0.41f } }, {} },
        { "Stutter Step", { { "tempo", 120.0f }, { "globalStutter", 1.0f }, { "allTime", 0.4f }, { "kickDecay", 0.35f }, { "volume", 0.42f } }, {} },
        { "Paper Boats", { { "tempo", 112.0f }, { "kickPitch", 0.35f }, { "p9Level", 0.65f }, { "p8Level", 0.45f }, { "closedDecay", 0.6f }, { "snappy", 0.8f }, { "snareDecay", 0.1f }, { "volume", 0.43f } }, {} },
        { "Last Orders", { { "tempo", 128.0f }, { "click", 0.7f }, { "kickDecay", 0.42f }, { "grain", 0.55f }, { "openDecay", 0.45f }, { "volume", 0.40f } }, {} },
    };
    return presets;
}
} // namespace omega::volcabeats
