#pragma once

namespace omega
{
// Who a product is, passed to ProcessorBase instead of read from the JucePlugin_* macros: those
// name the binary, and one Omega Rack binary holds every instrument. A product declares one as
// `static constexpr omega::ProductInfo product { ... }` on its processor.
struct ProductInfo
{
    const char* name;    // display name, exactly the plugin's product name ("Omega DFAM"); also the preset folder
    const char* typeId;  // stable id a saved rack names the instrument by ("dfam"); never changes once released
    bool acceptsMidi = true;
    bool producesMidi = false;
    bool isMidiEffect = false;
};
} // namespace omega
