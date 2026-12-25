#pragma once

#include <vector>

namespace omega
{
// One parameter a factory preset sets. The value is in the parameter's own units: a knob's real
// range, a choice's index, 0 or 1 for a switch. Anything a preset leaves out stays at Init.
struct PresetValue
{
    const char* id;
    float value;
};

// One cable: the input's id (as in the product's patch bay; "vcf.2" stacks a second in it) and the label of the output feeding it.
struct PresetCable
{
    const char* input;
    const char* source;
};

struct FactoryPreset
{
    const char* name;
    std::vector<PresetValue> values;
    std::vector<PresetCable> cables;
};
} // namespace omega
