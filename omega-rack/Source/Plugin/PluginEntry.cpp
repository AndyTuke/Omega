// The host's entry point, alone in its own file as in every Omega product.
#include "Plugin/RackProcessor.h"

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new omega::rack::RackProcessor();
}
