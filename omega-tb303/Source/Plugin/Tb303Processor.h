#pragma once

#include <Plugin/BassLineProcessor.h>

namespace omega::tb303
{
// The TB-303, the bass line machine of 1981: its voice is worked out from its circuit (Audio/BassLineCircuit.h).
// Its sequencer and keys are shared with the machines that came after it (omega-core, namespace omega::bassline).
class Tb303Processor : public omega::bassline::BassLineProcessor
{
public:
    // Who this product is; passed to the base instead of read from the JucePlugin_* macros (Omega Rack holds every instrument).
    static constexpr omega::ProductInfo product = omega::products::tb303;

    Tb303Processor();
    juce::AudioProcessorEditor* createEditor() override;

protected:
    const std::vector<omega::FactoryPreset>& presetTable() const override;
};
} // namespace omega::tb303
