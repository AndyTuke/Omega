#pragma once

#include <Plugin/FactoryPreset.h>

#include <vector>

namespace omega::volcadrum
{
// Our own kits and beats. The kit is in VolcaDrumKits.cpp and what it plays in VolcaDrumBeats.cpp, by these names.
inline const std::vector<omega::FactoryPreset>& factoryPresets()
{
    static const std::vector<omega::FactoryPreset> presets
    {
        { "First Light", { { "tempo", 112.0f }, { "volume", 0.52f } }, {} },
        { "Glass Bottles", { { "tempo", 104.0f }, { "swing", 0.08f }, { "volume", 0.67f } }, {} },
        { "Rust Belt", { { "tempo", 126.0f }, { "volume", 0.39f } }, {} },
        { "Pocket Tabla", { { "tempo", 98.0f }, { "swing", 0.06f }, { "volume", 0.64f } }, {} },
        { "Circuit Rain", { { "tempo", 120.0f }, { "volume", 0.67f } }, {} },
        { "Heavy Water", { { "tempo", 82.0f }, { "swing", 0.12f }, { "volume", 0.42f } }, {} },
        { "Paper Tiger", { { "tempo", 132.0f }, { "swing", 0.05f }, { "volume", 0.60f } }, {} },
        { "Night Factory", { { "tempo", 134.0f }, { "volume", 0.48f } }, {} },
        { "Marble Run", { { "tempo", 108.0f }, { "volume", 0.74f } }, {} },
        { "Bad Wiring", { { "tempo", 140.0f }, { "volume", 0.63f } }, {} },
        { "Long Corridor", { { "tempo", 94.0f }, { "swing", 0.10f }, { "volume", 0.64f } }, {} },
        { "Wooden Spoons", { { "tempo", 116.0f }, { "volume", 0.65f } }, {} },
        { "Deep Six", { { "tempo", 122.0f }, { "swing", 0.06f }, { "volume", 0.56f } }, {} },
        { "Tin Angels", { { "tempo", 100.0f }, { "volume", 0.75f } }, {} },
        { "Slow Machines", { { "tempo", 88.0f }, { "volume", 0.36f } }, {} },
    };
    return presets;
}
} // namespace omega::volcadrum
