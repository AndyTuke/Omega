#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

namespace omega
{
// An on/off parameter that holds exactly 0 or 1. juce::AudioParameterBool keeps whatever value a host
// sets (0.63 means on, and getValue() then says 0.63), and APVTS skips restoring a parameter whose
// rounded value already matches. A project load could then leave 0.77 where 0.63 was saved: the
// same setting, but not the value the host asked for (pluginval's state restoration test fails at
// random on it). A choice parameter already snaps the same way.
// A project saves the value the APVTS tree holds, 0 or 1, as it did for AudioParameterBool.
class ToggleParameter : public juce::RangedAudioParameter
{
public:
    ToggleParameter (const juce::ParameterID& parameterId, const juce::String& parameterName, bool defaultOn)
        : RangedAudioParameter (parameterId, parameterName),
          value (defaultOn ? 1.0f : 0.0f),
          defaultValue (value)
    {
    }

    bool get() const noexcept { return value.load (std::memory_order_relaxed) >= 0.5f; }

    float getValue() const override { return value.load (std::memory_order_relaxed); }
    void setValue (float newValue) override { value.store (newValue >= 0.5f ? 1.0f : 0.0f, std::memory_order_relaxed); }
    float getDefaultValue() const override { return defaultValue; }
    int getNumSteps() const override { return 2; }
    bool isDiscrete() const override { return true; }
    bool isBoolean() const override { return true; }

    juce::String getText (float v, int /*maximumLength*/) const override { return v >= 0.5f ? "On" : "Off"; }

    float getValueForText (const juce::String& text) const override
    {
        const auto t = text.trim().toLowerCase();
        if (t == "on" || t == "yes" || t == "true")
            return 1.0f;
        if (t == "off" || t == "no" || t == "false")
            return 0.0f;
        return t.getFloatValue() >= 0.5f ? 1.0f : 0.0f;
    }

    juce::StringArray getAllValueStrings() const override { return { "Off", "On" }; }

    const juce::NormalisableRange<float>& getNormalisableRange() const override { return range; }

private:
    const juce::NormalisableRange<float> range { 0.0f, 1.0f, 1.0f };
    std::atomic<float> value;
    const float defaultValue;
};
} // namespace omega
