#pragma once

#include "Plugin/Seq1601Processor.h"

#include <initializer_list>
#include <vector>

namespace omega::seq1601
{
// Our own sequences. A step is its semitone above the lowest, from 0 to 24, and the bus its switch is on: a step on bus 1
// plays a note.
inline const std::vector<omega::FactoryPreset>& factoryPresets()
{
    const auto make = [] (const char* name, std::initializer_list<int> semitones, const char* busses, std::vector<omega::PresetValue> others = {},
                          std::vector<omega::PresetCable> cables = {})
    {
        omega::FactoryPreset p { name, {}, std::move (cables) };
        size_t i = 0;
        for (const int semitone : semitones)
        {
            p.values.push_back ({ sliderSpecs[i].id, (float) semitone / 24.0f });
            p.values.push_back ({ ids::gates[i], (float) ('3' - busses[i]) });
            ++i;
        }
        p.values.insert (p.values.end(), others.begin(), others.end());
        return p;
    };
    static const std::vector<omega::FactoryPreset> presets
    {
        make ("Minor Walk", { 0, 12, 3, 7, 0, 15, 10, 7, 0, 12, 3, 7, 10, 7, 3, 2 }, "1111111111111111"),
        make ("Rests On Bus 2", { 0, 0, 12, 0, 3, 0, 12, 10, 0, 0, 12, 0, 5, 3, 15, 12 }, "1211121121211211"),
        make ("Two Rows, Two Lengths", { 0, 7, 12, 7, 3, 7, 10, 7, 12, 15, 19, 14, 17, 12, 10, 12 }, "1111111111111311", { { ids::rows, 1.0f }, { ids::busThree, 0.0f } }),
        make ("Twelve Steps", { 0, 7, 12, 3, 7, 15, 2, 10, 14, 5, 8, 17, 0, 0, 0, 0 }, "1111111111113111", { { ids::busThree, 0.0f } }),
        make ("Skipped Beats", { 0, 3, 5, 7, 10, 12, 15, 17, 0, 3, 5, 7, 10, 12, 15, 17 }, "1311131111311311", { { ids::busThree, 2.0f } }),
        make ("Pentatonic Dice", { 0, 3, 5, 7, 10, 12, 15, 17, 0, 3, 5, 7, 10, 12, 19, 24 }, "1121112111121121", { { ids::order, 1.0f } }),
        make ("Hurried Steps", { 0, 0, 12, 0, 0, 10, 0, 7, 0, 0, 12, 0, 3, 3, 15, 3 }, "2211222122112211", { { ids::source, 0.0f }, { "clockRate", 100.0f }, { "clockFm", 0.5f } }),
        make ("Row B Moves Row A", { 0, 12, 7, 12, 3, 12, 7, 10, 0, 0, 0, 0, 5, 5, 3, 3 }, "1111111122222222", { { ids::rows, 1.0f } }, { { "cvIn", "QUANTIZED B" } }),
    };
    return presets;
}
} // namespace omega::seq1601
