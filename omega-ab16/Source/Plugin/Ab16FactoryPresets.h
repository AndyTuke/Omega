#pragma once

#include "Plugin/Ab16Processor.h"

#include <initializer_list>
#include <vector>

namespace omega::ab16
{
// Our own sequences. Both rows are in semitones above the lowest, from 0 to 24, on the 2 V range.
inline const std::vector<omega::FactoryPreset>& factoryPresets()
{
    using Steps = std::initializer_list<int>; // numbered from 1; row B is 9 to 16
    struct Marks { Steps rests, skipped, slides; };
    const auto make = [] (const char* name, Mode mode, Steps a, Steps b, const Marks& marks = {}, std::vector<omega::PresetValue> others = {})
    {
        omega::FactoryPreset p { name, { { ids::mode, (float) mode } }, {} };
        int knob = firstStep;
        for (const auto& row : { a, b })
            for (const int v : row)
                p.values.push_back ({ knobSpecs[knob++].id, (float) v / 24.0f });
        const auto mark = [&p] (ids::StepSwitch which, Steps steps, float value)
        {
            for (const int s : steps)
                p.values.push_back ({ ids::stepSwitches[which][s - 1], value });
        };
        mark (ids::gate, marks.rests, 0.0f);
        mark (ids::active, marks.skipped, 0.0f);
        mark (ids::slide, marks.slides, 1.0f);
        p.values.insert (p.values.end(), others.begin(), others.end());
        return p;
    };
    static const std::vector<omega::FactoryPreset> presets
    {
        make ("Bass And Bells", parallel, { 0, 12, 3, 7, 0, 15, 10, 7 }, { 12, 12, 15, 19, 12, 22, 19, 14 }, { { 9, 11, 14 }, {}, {} }),
        make ("Sixteen Steps Down", order, { 0, 0, 12, 0, 3, 0, 10, 12 }, { 0, 0, 12, 0, 5, 3, 7, 10 }, { { 2, 8, 12 }, {}, { 7, 14 } }),
        make ("Hocket", alternate, { 0, 0, 3, 3, 5, 5, 7, 10 }, { 12, 15, 12, 19, 17, 12, 15, 22 }, { { 11, 13 }, {}, {} }),
        make ("Seven Over Five", parallel, { 0, 7, 12, 10, 3, 5, 7, 0 }, { 12, 19, 24, 15, 22, 0, 0, 0 }, { {}, { 8, 14, 15, 16 }, {} }),
        make ("There And Back Again", turn, { 0, 3, 7, 10, 12, 15, 19, 22 }, { 24, 22, 19, 17, 15, 12, 10, 7 }, { { 10, 13 }, {}, {} }, { { "duty", 0.35f } }),
        make ("Long And Short", cvDuty, { 0, 0, 12, 10, 0, 3, 7, 5 }, { 20, 3, 3, 12, 20, 3, 8, 16 }),
        make ("Rubber Band", cvSlide, { 0, 12, 3, 15, 0, 19, 7, 10 }, { 0, 18, 0, 24, 6, 20, 0, 12 }, {}, { { "duty", 0.8f } }),
        make ("Dice In Minor", dutyRandom, { 0, 3, 7, 12, 15, 10, 19, 24 }, { 3, 6, 12, 4, 20, 8, 3, 16 }, {}, { { ids::behaviours[0], (float) minor }, { ids::behaviours[1], (float) minor } }),
        make ("Lucky Pentatonic", randomly, { 0, 4, 7, 12, 14, 17, 19, 24 }, { 0, 2, 5, 9, 12, 16, 21, 23 }, { { 3, 10, 14 }, {}, {} }, { { ids::behaviours[0], (float) custom1 }, { ids::behaviours[1], (float) custom1 } }),
    };
    return presets;
}
} // namespace omega::ab16
