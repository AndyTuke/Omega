// The host's entry point, alone in its own file: it is a global symbol, and Omega Rack links every
// instrument into one binary, so it must never sit in the instrument library.
#include "Plugin/Sp12Processor.h"

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new omega::sp12::Sp12Processor();
}
