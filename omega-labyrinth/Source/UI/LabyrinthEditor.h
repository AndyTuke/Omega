#pragma once

#include <UI/EditorBase.h>

namespace omega::labyrinth
{
class LabyrinthProcessor;

// Temporary editor: JUCE's generic parameter list, so every control and cable can be tried by
// ear. The real panel (knobs, LEDs and a cable view) replaces it.
class LabyrinthEditor : public omega::EditorBase
{
public:
    explicit LabyrinthEditor (LabyrinthProcessor&);
    void resized() override;

private:
    juce::GenericAudioProcessorEditor generic;
};
} // namespace omega::labyrinth
