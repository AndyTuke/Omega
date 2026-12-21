#include "UI/LabyrinthEditor.h"
#include "Plugin/LabyrinthProcessor.h"

namespace omega::labyrinth
{
LabyrinthEditor::LabyrinthEditor (LabyrinthProcessor& p)
    : EditorBase (p), generic (p)
{
    addAndMakeVisible (generic);
    setResizable (true, true);
    setSize (720, 760);
}

void LabyrinthEditor::resized()
{
    generic.setBounds (getLocalBounds());
}
} // namespace omega::labyrinth
