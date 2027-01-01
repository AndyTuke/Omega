#pragma once

#include <Plugin/FactoryPreset.h>

#include <vector>

namespace omega::drumtraks
{
// How loud and how high each drum is, and the tempo; the patterns stay as they are.
inline const std::vector<omega::FactoryPreset>& factoryPresets()
{
    static const std::vector<omega::FactoryPreset> presets
    {
        { "As It Left The Shop", {}, {} },
        { "Low And Heavy", { { "tempo", 88.0f }, { "bassVolume", 15.0f }, { "bassTuning", 2.0f }, { "snareTuning", 3.0f }, { "tom1Tuning", 4.0f }, { "tom2Tuning", 1.0f }, { "rimTuning", 5.0f },
                             { "clapsTuning", 4.0f }, { "closedHatTuning", 6.0f }, { "openHatTuning", 6.0f }, { "cowbellTuning", 2.0f }, { "crashTuning", 5.0f }, { "volume", 0.70f } }, {} },
        { "Bright And Quick", { { "tempo", 126.0f }, { "bassTuning", 11.0f }, { "snareTuning", 13.0f }, { "rimTuning", 12.0f }, { "tom1Tuning", 13.0f }, { "tom2Tuning", 9.0f }, { "clapsTuning", 11.0f },
                                { "closedHatTuning", 12.0f }, { "openHatTuning", 11.0f }, { "closedHatVolume", 11.0f }, { "cabasaTuning", 12.0f }, { "volume", 0.78f } }, {} },
        { "Basement Tape", { { "tempo", 112.0f }, { "bassVolume", 15.0f }, { "bassTuning", 5.0f }, { "snareVolume", 11.0f }, { "snareTuning", 1.0f }, { "closedHatVolume", 7.0f }, { "openHatVolume", 7.0f },
                             { "closedHatTuning", 1.0f }, { "openHatTuning", 1.0f }, { "clapsTuning", 1.0f }, { "rideTuning", 2.0f }, { "crashTuning", 1.0f }, { "tambourineTuning", 2.0f }, { "cabasaTuning", 2.0f }, { "volume", 0.70f } }, {} },
        { "Percussion Forward", { { "tempo", 118.0f }, { "bassVolume", 11.0f }, { "snareVolume", 10.0f }, { "rimVolume", 14.0f }, { "tambourineVolume", 14.0f }, { "cowbellVolume", 13.0f }, { "cabasaVolume", 15.0f },
                                  { "tom1Volume", 14.0f }, { "tom2Volume", 14.0f }, { "cowbellTuning", 9.0f }, { "tambourineTuning", 10.0f }, { "volume", 0.78f } }, {} },
        { "Hard Dance", { { "tempo", 132.0f }, { "bassVolume", 15.0f }, { "bassTuning", 8.0f }, { "snareVolume", 12.0f }, { "clapsVolume", 15.0f }, { "clapsTuning", 9.0f }, { "openHatVolume", 13.0f },
                          { "openHatTuning", 9.0f }, { "closedHatVolume", 9.0f }, { "rideVolume", 15.0f } }, {} },
    };
    return presets;
}
} // namespace omega::drumtraks
