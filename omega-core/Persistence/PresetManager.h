#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

namespace omega
{
class ProcessorBase;

// Presets: each one is a file holding the plugin's whole state (every parameter, every cable and
// its colour, the sequencer patterns), in the user's Documents folder under Omega\Presets\<plugin>.
// The current preset's name is kept in the state itself, so it comes back with the project.
// Message thread only.
class PresetManager
{
public:
    explicit PresetManager (ProcessorBase&);

    static constexpr const char* extension = ".omegapreset";
    static constexpr const char* initName = "Init";

    juce::File folder() const;
    // The product's folder in root. After a rename the presets under the former name are copied in first.
    static juce::File folderFor (const juce::File& root, const juce::String& name, const juce::String& formerName);
    void setFolder (const juce::File& f) { folderOverride = f; } // for tests

    juce::Array<juce::File> presets() const;  // sorted by name
    juce::String currentName() const;

    bool save (const juce::String& name);     // writes (or replaces) <name>.omegapreset
    bool load (const juce::File&);
    void loadInit();                          // the state a new instance starts in
    juce::StringArray factoryNames() const;   // the product's built-in presets
    void loadFactory (int index);
    bool isFactory (const juce::String& name) const { return factoryNames().contains (name); }
    bool remove (const juce::File&);          // what plays now stays as it is
    void step (int direction);                // next or previous preset (factory, then saved), wrapping round
    juce::File fileFor (const juce::String& name) const;

private:
    void setCurrentName (const juce::String&);

    ProcessorBase& processor;
    juce::File folderOverride;
};
} // namespace omega
