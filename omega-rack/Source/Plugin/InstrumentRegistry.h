#pragma once

#include <Plugin/SynthProcessor.h>

#include <functional>
#include <memory>
#include <vector>

namespace omega::rack
{
// The instruments a slot can hold. The only list in Omega that names every product, so it lives in
// the rack, never in omega-core.
struct InstrumentType
{
    enum Kind { drums, synths, sequencers, numKinds } kind; // the heading it is listed under
    const omega::ProductInfo* info;
    std::function<std::unique_ptr<omega::SynthProcessor>()> create;
};

const std::vector<InstrumentType>& instrumentTypes();

// The type a saved rack names by its type id ("dfam"); nullptr if there is none.
const InstrumentType* findInstrument (const juce::String& typeId);
} // namespace omega::rack
