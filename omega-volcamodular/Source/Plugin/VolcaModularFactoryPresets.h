#pragma once

#include <Plugin/FactoryPreset.h>

#include <vector>

namespace omega::volcamodular
{
// Our own patches. What they play is in VolcaModularLines.cpp, by these names; unlisted controls are at their first settings.
inline const std::vector<omega::FactoryPreset>& factoryPresets()
{
    static const std::vector<omega::FactoryPreset> presets
    {
        { "Glass Stairs", { { "tempo", 112.0f }, { "ratio", 0.75f }, { "fold", 0.1f }, { "mod", 0.0f }, { "release", 0.6f }, { "shape", 0.0f }, { "time", 0.45f }, { "space", 0.45f }, { "volume", 0.57f } },
          { { "trigger", "GATE" }, { "mod", "RISE-FALL +" }, { "lpg1Level", "RISE-FALL +" } } },
        { "Self Winding", { { "tempo", 96.0f }, { "ratio", 0.5f }, { "fold", 0.15f }, { "release", 0.55f }, { "shape", 0.5f }, { "time", 0.72f }, { "scaling", 0.35f }, { "volume", 0.30f } },
          { { "trigger", "RISE-FALL END" }, { "b", "RISE-FALL +" }, { "mod", "a+bxc" } } },
        { "Hollow Log", { { "tempo", 118.0f }, { "mod", 0.2f }, { "ratio", 0.25f }, { "shape", 0.0f }, { "time", 0.38f }, { "cutoff1", 0.6f }, { "space", 0.35f }, { "volume", 0.75f } },
          { { "trigger", "GATE" }, { "lpg1Level", "RISE-FALL +" } } },
        { "Two Doors", { { "tempo", 104.0f }, { "ratio", 0.75f }, { "fold", 0.25f }, { "release", 0.4f }, { "shape", 0.05f }, { "time", 0.6f }, { "space", 0.4f }, { "volume", 0.31f } },
          { { "trigger", "GATE /3" }, { "lpg2", "MODULATOR" }, { "lpg2Level", "RISE-FALL +" } } },
        { "Lost Property", { { "tempo", 124.0f }, { "fold", 0.15f }, { "mod", 0.35f }, { "ratio", 0.4f }, { "release", 0.42f }, { "space", 0.3f }, { "volume", 0.31f } },
          { { "hold", "GATE" }, { "ratio", "WOGGLE STEPPED" } } },
        { "Slow Weather", { { "tempo", 70.0f }, { "fold", 0.3f }, { "mod", 0.1f }, { "attack", 0.85f }, { "release", 0.85f }, { "shape", 0.5f }, { "time", 0.75f }, { "cutoff1", 0.6f }, { "space", 0.8f }, { "volume", 0.29f } },
          { { "trigger", "RISE-FALL END" }, { "hold", "RISE-FALL END" }, { "fold", "WOGGLE SMOOTH" } } },
        { "Every Third", { { "tempo", 132.0f }, { "fold", 0.1f }, { "mod", 0.05f }, { "shape", 0.0f }, { "time", 0.5f }, { "space", 0.25f }, { "volume", 0.31f } },
          { { "trigger", "GATE /3" }, { "fold", "RISE-FALL +" } } },
        { "Cicadas", { { "tempo", 90.0f }, { "ratio", 0.3f }, { "fold", 0.2f }, { "release", 0.62f }, { "shape", 0.4f }, { "time", 0.25f }, { "scaling", 0.5f }, { "space", 0.55f }, { "volume", 0.32f } },
          { { "trigger", "RISE-FALL END" }, { "b", "RISE-FALL +" }, { "mod", "a+bxc" } } },
        { "Cellar Bass", { { "tempo", 120.0f }, { "ratio", 0.15f }, { "mod", 0.15f }, { "release", 0.45f }, { "cutoff1", 0.45f }, { "space", 0.0f }, { "volume", 0.25f } },
          { { "fold", "AHR +" } } },
        { "Tea Garden", { { "tempo", 100.0f }, { "scale", 11.0f }, { "stepOrder", 2.0f }, { "ratio", 0.87f }, { "fold", 0.05f }, { "shape", 0.0f }, { "time", 0.52f }, { "space", 0.5f }, { "volume", 0.48f } },
          { { "trigger", "GATE" }, { "mod", "RISE-FALL +" }, { "lpg1Level", "RISE-FALL +" } } },
        { "Pendulum", { { "tempo", 108.0f }, { "stepOrder", 1.0f }, { "fold", 0.15f }, { "release", 0.5f }, { "cutoff1", 0.65f }, { "shape", 0.2f }, { "time", 0.55f }, { "volume", 0.32f } },
          { { "trigger", "GATE /2" }, { "fold", "RISE-FALL +" } } },
        { "Rusty Gate", { { "tempo", 126.0f }, { "mod", 0.55f }, { "fold", 0.45f }, { "release", 0.35f }, { "cutoff1", 0.7f }, { "space", 0.15f }, { "volume", 0.30f } },
          { { "mod", "AHR -" } } },
        { "Uneven Floor", { { "tempo", 116.0f }, { "fold", 0.2f }, { "release", 0.42f }, { "scaling", 0.6f }, { "volume", 0.30f } },
          { { "hold", "GATE" }, { "b", "WOGGLE SMOOTH" }, { "release", "a+bxc" }, { "fold", "WOGGLE STEPPED" } } },
        { "Lighthouse", { { "tempo", 80.0f }, { "ratio", 1.0f }, { "fold", 0.05f }, { "attack", 0.6f }, { "release", 0.75f }, { "shape", 0.5f }, { "time", 0.8f }, { "space", 0.75f }, { "volume", 0.32f } },
          { { "trigger", "RISE-FALL END" }, { "fold", "RISE-FALL +" }, { "lpg2", "MODULATOR" }, { "lpg2Level", "RISE-FALL -" } } },
        { "Tin Birds", { { "tempo", 138.0f }, { "mod", 0.3f }, { "fold", 0.0f }, { "shape", 0.0f }, { "time", 0.33f }, { "space", 0.5f }, { "volume", 0.76f } },
          { { "trigger", "GATE" }, { "lpg1Level", "RISE-FALL +" }, { "hold", "GATE /4" }, { "mod", "WOGGLE STEPPED" } } },
    };
    return presets;
}
} // namespace omega::volcamodular
