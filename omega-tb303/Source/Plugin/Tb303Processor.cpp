#include "Plugin/Tb303Processor.h"
#include "Plugin/Tb303FactoryPresets.h"
#include "UI/Tb303Editor.h"

namespace omega::tb303
{
Tb303Processor::Tb303Processor() : BassLineProcessor (product, "OmegaTb303", omega::bassline::original) { captureDefaultState(); }

juce::AudioProcessorEditor* Tb303Processor::createEditor() { return new Tb303Editor (*this); }
const std::vector<omega::FactoryPreset>& Tb303Processor::presetTable() const { return factoryPresets(); }
} // namespace omega::tb303
