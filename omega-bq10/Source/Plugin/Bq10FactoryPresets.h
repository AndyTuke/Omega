#pragma once

#include "Plugin/Bq10Processor.h"

#include <initializer_list>
#include <vector>

namespace omega::bq10
{
// Our own sequences. Rows A and B are in semitones above the lowest, from 0 to 24, on the 2 V range; row C in tenths of its own.
inline const std::vector<omega::FactoryPreset>& factoryPresets()
{
    const auto make = [] (const char* name, Mode mode, std::initializer_list<int> a, std::initializer_list<int> b, std::initializer_list<int> c,
                          std::vector<omega::PresetValue> others = {}, std::vector<omega::PresetCable> cables = {})
    {
        omega::FactoryPreset p { name, { { ids::mode, (float) mode } }, std::move (cables) };
        const auto fill = [&p] (int first, std::initializer_list<int> values, float whole)
        {
            for (const int v : values)
                p.values.push_back ({ knobSpecs[first++].id, (float) v / whole });
        };
        fill (rowA, a, 24.0f);
        fill (rowB, b, 24.0f);
        fill (rowC, c, 10.0f);
        p.values.insert (p.values.end(), others.begin(), others.end());
        return p;
    };
    static const std::vector<omega::FactoryPreset> presets
    {
        make ("Sixteen Down Low", continuous, { 0, 0, 12, 0, 3, 0, 10, 12 }, { 0, 0, 12, 0, 5, 3, 7, 10 }, { 2, 4, 8, 2, 6, 2, 9, 5 }),
        make ("There And Back", continuousReverse, { 0, 3, 7, 10, 12, 15, 19, 22 }, { 2, 5, 9, 12, 14, 17, 21, 24 }, { 1, 2, 3, 4, 5, 6, 7, 8 }),
        make ("Question And Answer", alternate, { 0, 0, 3, 3, 5, 5, 7, 10 }, { 12, 15, 12, 19, 17, 12, 15, 22 }, { 9, 3, 7, 3, 9, 3, 7, 5 }),
        make ("Two Voices And A Filter", threeChannel, { 0, 0, 0, 7, 0, 0, 10, 7 }, { 12, 15, 19, 15, 22, 19, 15, 14 }, { 0, 3, 6, 9, 10, 8, 5, 2 }),
        make ("Five Steps", threeChannel, { 0, 12, 7, 3, 10, 0, 0, 0 }, { 12, 24, 19, 15, 22, 0, 0, 0 }, { 2, 8, 5, 9, 3, 0, 0, 0 }, {}, { { "reset", "TRIGGER 6" } }),
        make ("Slides", continuous, { 0, 12, 0, 0, 15, 3, 0, 10 }, { 5, 17, 5, 5, 20, 8, 7, 14 }, { 5, 9, 2, 5, 9, 2, 5, 7 }, { { "portamentoA", 0.45f }, { "duty", 0.8f } }),
        make ("Lucky Dip", randomly, { 0, 3, 5, 7, 10, 12, 15, 17 }, { 0, 7, 12, 19, 24, 12, 0, 10 }, { 3, 6, 9, 2, 5, 8, 1, 4 }),
        make ("Clock Pushed By C", continuous, { 0, 7, 12, 7, 0, 10, 12, 15 }, { 0, 7, 12, 7, 3, 10, 15, 19 }, { 0, 0, 0, 0, 4, 4, 0, 4 }, { { ids::source, 0.0f }, { "clockRate", 110.0f }, { ids::ranges[2], 1.0f } }, { { "speedUp", "CH C" } }),
    };
    return presets;
}
} // namespace omega::bq10
