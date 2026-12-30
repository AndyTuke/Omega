#pragma once

#include "Sequencer/OxiOneClip.h"

#include <juce_audio_basics/juce_audio_basics.h>

#include <memory>

namespace omega::oxione
{
// The notes in the first eight bars of a MIDI file, all its tracks together; nullptr if there are none or it is not one.
std::shared_ptr<const Clip> readMidiFile (const juce::File&);
// As a pattern keeps it in a saved project.
juce::String clipText (const Clip&);
std::shared_ptr<const Clip> clipFrom (const juce::String& name, const juce::String& text);
} // namespace omega::oxione
