#pragma once

#include "Plugin/RackProcessor.h"

#include <UI/EditorBase.h>
#include <UI/OmegaLookAndFeel.h>

#include <memory>

namespace omega::rack
{
// The Omega Rack window (docs/rack/design-ui.md): the rack bar along the top, the slots in one
// column that scrolls (each a header rail, then its instrument's own panel, a blank plate when
// empty, or nothing when folded), the rack panel (OUT 1 to 8 and the mixer) and one status bar
// pinned at the bottom. One cable layer over the slots and the rack panel draws every cable and takes
// every patching gesture, inside a panel or between panels. Everything is laid out in reference
// pixels, 1500 wide, and scaled as a whole by the zoom.
class RackEditor : public omega::EditorBase, private juce::ChangeListener
{
public:
    explicit RackEditor (RackProcessor&);
    ~RackEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    bool keyPressed (const juce::KeyPress&) override;
    bool keyStateChanged (bool isKeyDown) override;

    class Content;

private:
    void changeListenerCallback (juce::ChangeBroadcaster*) override;
    double currentZoom() const;
    // anchor: a point of this window that keeps showing the same place in the slots (Ctrl and the wheel).
    void stepZoom (int direction, juce::Point<int> anchor = { -1, -1 });
    void setManualZoom (double zoom);
    void showZoomMenu();
    void fit();

    RackProcessor& rack;
    bool spaceHeld = false;
    omega::ui::OmegaLookAndFeel lookAndFeel;
    std::unique_ptr<Content> content;
    bool zoomFits = true;    // Fit: follows the window
    double zoomManual = 1.0; // otherwise
};
} // namespace omega::rack
