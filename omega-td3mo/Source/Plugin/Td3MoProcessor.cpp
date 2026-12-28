#include "Plugin/Td3MoProcessor.h"
#include "Plugin/Td3MoFactoryPresets.h"

#include <UI/BassLineEditor.h>
#include <omega_td3mo_art.h>

namespace omega::td3mo
{
Td3MoProcessor::Td3MoProcessor() : BassLineProcessor (product, "OmegaTd3Mo", omega::bassline::modded) { captureDefaultState(); }

juce::AudioProcessorEditor* Td3MoProcessor::createEditor() { return new omega::bassline::BassLineEditor (*this, { omega_td3mo_art::facetd3mo_jpg, omega_td3mo_art::facetd3mo_jpgSize }); }
const std::vector<omega::FactoryPreset>& Td3MoProcessor::presetTable() const { return factoryPresets(); }
} // namespace omega::td3mo
