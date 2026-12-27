#include "Plugin/Td3Processor.h"
#include "Plugin/Td3FactoryPresets.h"

#include <UI/BassLineEditor.h>

namespace omega::td3
{
Td3Processor::Td3Processor() : BassLineProcessor (product, "OmegaTd3", omega::bassline::plain) { captureDefaultState(); }

juce::AudioProcessorEditor* Td3Processor::createEditor() { return new omega::bassline::BassLineEditor (*this); }
const std::vector<omega::FactoryPreset>& Td3Processor::presetTable() const { return factoryPresets(); }
} // namespace omega::td3
