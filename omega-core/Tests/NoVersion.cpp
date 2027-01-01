// For test programs without a plugin in them.
#include <Plugin/BuildVersion.h>

const omega::BuildVersion& omega::buildVersion() noexcept
{
    static constexpr BuildVersion none { "0", "", "" };
    return none;
}
