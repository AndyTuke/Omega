#pragma once

#include <Plugin/BassLineProcessor.h>

namespace omega::td3mo
{
// The TD-3-MO: the bass line machine with a sub oscillator, more knobs for the envelopes and the filter, and thirteen sockets.
// Everything but its name and its sounds is shared with the other one (omega-core, namespace omega::bassline).
class Td3MoProcessor : public omega::bassline::BassLineProcessor
{
public:
    // Who this product is; passed to the base instead of read from the JucePlugin_* macros (Omega Rack holds every instrument).
    static constexpr omega::ProductInfo product = omega::products::td3mo;

    Td3MoProcessor();
    juce::AudioProcessorEditor* createEditor() override;

protected:
    const std::vector<omega::FactoryPreset>& presetTable() const override;
};
} // namespace omega::td3mo
