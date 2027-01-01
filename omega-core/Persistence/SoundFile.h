#pragma once

#include <juce_core/juce_core.h>

#include <vector>

namespace omega
{
// A sound file, both sides together and brought to a rate. Not on the audio thread.
juce::Result readSoundFile (const juce::File&, double rate, double longestSeconds, std::vector<float>& into);

// A recording at another rate, brought to this one. What lies above half of the lower one goes first.
std::vector<float> resampled (const std::vector<float>&, double from, double to);
} // namespace omega
