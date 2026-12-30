// The host's entry point, alone in its own file: it is a global symbol, and Omega Rack links every
// instrument into one binary, so it must never sit in the instrument library.
#include "Plugin/Tb303Processor.h"

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new omega::tb303::Tb303Processor();
}
