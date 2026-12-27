#pragma once

#include <UI/StepBoxPanel.h>

namespace omega::minipops7::print
{
inline const juce::Colour ink { 0xff11110e }, paper { 0xffcdc7a2 }, orange { 0xffc2431e };

// Everything printed on the case but the green blocks. title: the name in its frame; lip: letters pressed into the
// front edge, spread along it.
void paint (juce::Graphics&, const juce::String& title, const juce::String& lip);
void paintBarWord (juce::Graphics&, int key, bool chosen);
} // namespace omega::minipops7::print
