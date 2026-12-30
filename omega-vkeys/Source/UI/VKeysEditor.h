#pragma once

#include "Audio/VKeysParams.h"

#include <UI/NoteKeyEditor.h>

namespace omega::vkeys
{
class VKeysProcessor;

// The V-Keys' front panel. Its sixteen naturals are the keys that do everything; the eleven sharps are only a keyboard's. It
// has no display: the status bar says what one would.
class VKeysEditor : public omega::ui::NoteKeyEditor
{
public:
    explicit VKeysEditor (VKeysProcessor&);

private:
    void addKnobs();
    void addButtons();
    void addKeys();
    void showSettingsMenu();

    int noteOfKey (int key) const override; // the sharps come after the sixteen
    void pressWithFunc (int key) override;
    void loadOrSave (int key, bool saves) override { loadOrSaveSequence (key, saves, numSequences); }
    juce::String funcHint (int key) const override;
    juce::String memoryHint (int key) const override { return key < numSequences ? TouchKeyEditor::memoryHint (key) : juce::String(); }
    void showOwn() override;
    juce::Colour keyColour (bool isHeld) const override;
    std::uint32_t functionsOn() const;

    std::array<omega::ui::LedButton*, 11> sharps {};
};
} // namespace omega::vkeys
