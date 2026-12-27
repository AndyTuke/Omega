#pragma once

#include <Plugin/BassLineProcessor.h>

namespace omega::td3
{
// The TD-3: the bass line machine as the original had it, with a distortion pedal after it.
// Everything but its name and its sounds is shared with the other one (omega-core, namespace omega::bassline).
class Td3Processor : public omega::bassline::BassLineProcessor
{
public:
    // Who this product is; passed to the base instead of read from the JucePlugin_* macros (Omega Rack holds every instrument).
    static constexpr omega::ProductInfo product = omega::products::td3;

    Td3Processor();
    juce::AudioProcessorEditor* createEditor() override;

protected:
    const std::vector<omega::FactoryPreset>& presetTable() const override;
};
} // namespace omega::td3
