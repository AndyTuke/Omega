#pragma once

#include <string_view>

namespace omega
{
// Who a product is, passed to ProcessorBase instead of read from the JucePlugin_* macros: those
// name the binary, and one Omega Rack binary holds every instrument. Each product's is generated from
// product-names.json (OmegaProductNames.h) and declared on its processor as
// `static constexpr omega::ProductInfo product = omega::products::<type id>;`.
struct ProductInfo
{
    const char* name;    // display name, exactly the plugin's product name; also the preset folder
    const char* typeId;  // stable id a saved rack names the instrument by ("dfam"); never changes, whatever the name
    const char* panelTitle = ""; // printed on the panel, with two small lines beside it
    const char* panelLine1 = "";
    const char* panelLine2 = "";
    const char* formerName = ""; // the name before this one, whose presets are carried over; may be empty
    bool acceptsMidi = true;
    bool producesMidi = false;
    bool isMidiEffect = false;
};

// A sequencer that plays other instruments: the same product, with notes going out to the host.
constexpr ProductInfo sendingNotes (ProductInfo info)
{
    info.producesMidi = true;
    return info;
}

// The name without the family's "Omega " in front, for places that already say Omega.
constexpr const char* shortName (const ProductInfo& info)
{
    constexpr std::string_view family = "Omega ";
    return std::string_view (info.name).substr (0, family.size()) == family ? info.name + family.size() : info.name;
}
} // namespace omega
