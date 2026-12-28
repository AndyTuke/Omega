#include "Plugin/Td3Processor.h"
#include "Plugin/Td3FactoryPresets.h"

#include <UI/BassLineEditor.h>
#include <omega_td3_art.h>

namespace omega::td3
{
Td3Processor::Td3Processor() : BassLineProcessor (product, "OmegaTd3", omega::bassline::plain) { captureDefaultState(); }

juce::AudioProcessorEditor* Td3Processor::createEditor() { return new omega::bassline::BassLineEditor (*this, { omega_td3_art::facetd3_jpg, omega_td3_art::facetd3_jpgSize }); }
const std::vector<omega::FactoryPreset>& Td3Processor::presetTable() const { return factoryPresets(); }
} // namespace omega::td3
