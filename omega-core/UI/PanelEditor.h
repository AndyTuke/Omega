#pragma once

#include "UI/EditorBase.h"
#include "UI/OmegaLookAndFeel.h"
#include "UI/PanelControls.h"
#include "UI/PatchPanel.h"
#include "UI/TopBar.h"
#include "UI/Theme.h"

#include <memory>
#include <vector>

namespace omega::ui
{
// The shared shell of a front panel: the black panel between its walnut cheeks, screws, printed
// text and lines, the status bar, the preset selector, and the helpers a product uses to place
// knobs, buttons, switches, lights and the patch bay. A product's editor derives from this, lays its
// controls out in its constructor, and calls finish(). Layouts are authored in the pixels of the
// original's manual picture and converted with X() and Y() into the editor's fixed reference size,
// which scales as a whole when the window is resized.
//
// Every control is a parameter (or a cable parameter), so an editor only ever talks to the audio
// thread through the host's parameter system, and reads anything it shows (lights, steps) from
// values the processor publishes.
class PanelEditor : public omega::EditorBase, private juce::Timer
{
public:
    static constexpr int referenceWidth = size::panelWidth;
    static constexpr int referenceHeight = size::editorHeight; // without the top bar
    static constexpr int cheek = size::cheek;

    PanelEditor (omega::ProcessorBase&);
    ~PanelEditor() override;

    void resized() override;

    // Overlapping controls found by finish(), as text, for the preview program to print.
    const juce::StringArray& overlaps() const noexcept { return overlapReport; }

    PatchPanel* patchPanel() noexcept override { return patchArea.get(); }
    void showInside (StatusBar& windowStatus) override;
    juce::Component* presetSelector() noexcept override { return &topBar->presets; }
    // The panel's height above its status strip: what a window showing it inside shows.
    static constexpr int panelHeight = size::panelHeight;

protected:
    // A jack's centre: in manual-picture pixels, or (referencePixels) straight in the panel's own pixels.
    struct JackPlace { const char* id; bool output; double x, y; bool referencePixels = false; };

    // --- Coordinates ---
    // A point in the manual picture to the panel's reference pixels: ref = offset + picture * scale.
    void setPictureMapping (double scale, double originX, double originY, double offsetX = cheek, double offsetY = 14.0);
    int X (double pictureX) const noexcept { return (int) std::lround (offsetX + (pictureX - originX) * scale); }
    int Y (double pictureY) const noexcept { return (int) std::lround (offsetY + (pictureY - originY) * scale); }

    // --- Printed panel ---
    void setTitlePosition (int x, int y, int markX, int markY = -1); // markY: the title's height unless given
    void printLabel (const juce::String& text, int x, int y, float size = 11.5f, bool bold = true);
    void printLegend (const juce::String& text, int x, int y, float size = 9.5f) { printLabel (text, x, y, size, false); }
    void printLine (double x1, double y1, double x2, double y2, float thickness = 1.2f);
    void printBox (juce::Rectangle<int> area, float thickness = 1.2f);   // an outlined group
    // Text printed beside a knob's ring: its two ends below it (20Hz, 20kHz), or its top ends (the filter's 200Hz, 2kHz).
    void printEnds (int x, int y, int diameter, const juce::String& left, const juce::String& right, bool top = false);
    void printBipolar (int x, int y, int diameter) { printEnds (x, y, diameter, "(-)", "(+)"); }
    void printHostJack (const juce::String& text, int x, int y);          // the host's MIDI input, drawn as a jack
    void paintExtras (std::function<void (juce::Graphics&)> painter);     // anything else printed on the panel
    // Lettering for a panel that is not black: ink on the panel, paper for lettering on a box of ink, and small readouts.
    void setInk (juce::Colour ink, juce::Colour paper, juce::Colour readout);
    void setPointer (juce::Colour); // the line on the knobs
    void printColoured (const juce::String& text, int x, int y, float size, juce::Colour, bool bold = true);
    void addCustom (std::unique_ptr<juce::Component>, juce::Rectangle<int> bounds); // a product's own control, under those added later
    // A photographed face, the product's own (art::Face), instead of plain black. Whole: it is the instrument's own case, so
    // its own window shows it without the walnut ends; the rack still puts its boards either side.
    void setFace (const art::Face&, bool whole = false);
    void hideTitle();                                                     // the product prints its own name and mark
    void setRoundJacks();                                                 // after patchBay: plain black jacks, their names printed by the product
    void setJacksInFace(); // the face shows them already; call after patchBay
    void setJackNamesHidden();                                            // after patchBay: metal jacks, their names printed by the product

    // --- Controls (x, y are the control's centre) ---
    PanelKnob& knob (const juce::String& id, const juce::String& label, int x, int y, int diameter, int labelDx = 0, int labelDy = 0);
    // A fader, its centre at x, y; length is how far the cap travels.
    PanelKnob& fader (const juce::String& id, int x, int y, int length, bool upright = false);
    PanelKnob& slimFader (const juce::String& id, int x, int y, int length); // upright, with a narrow black lever
    PanelKnob& blockFader (const juce::String& id, int x, int y, int length); // upright, with a black block that has a coloured stripe across it
    PanelKnob& chromeFader (const juce::String& id, int x, int y, int length); // upright, with a wide metal bar
    LedButton& led (const juce::String& label, int x, int y, LedButton::Look, juce::Colour, int diameter = 20, int width = 54, bool readout = false);
    LedButton& toggle (const juce::String& id, const juce::String& label, int x, int y, int width = 54, juce::Colour = colour::accent);
    LedButton& hold (const juce::String& id, const juce::String& label, int x, int y, LedButton::Look, juce::Colour, int diameter);
    LedButton& press (const juce::String& id, const juce::String& label, int x, int y, LedButton::Look, juce::Colour, int diameter = 20, int width = 54, bool readout = false);
    // Two press parameters on one button: a click fires the first, a right-click, shift-click or scroll down the second.
    // For a value that is stepped up and down by pulses (the readout shows where it is).
    LedButton& pressPair (const juce::String& upId, const juce::String& downId, const juce::String& label, int x, int y, int width = 54);
    // Steps a choice parameter through its values; its current value is the readout under the button.
    LedButton& cycle (const juce::String& id, const juce::String& label, int x, int y, int width = 72, bool lightWhenNotFirst = true);
    // A 2- or 3-position lever mapped to a choice parameter. choiceAtPosition[position] is the choice index.
    // names[position] is printed beside the position, on the given side, at the bat tip's height ("" for
    // none); the switch's target covers the names too. The hint says what each position does.
    enum class Side { left, right };
    ThreeWaySwitch& selector (const juce::String& id, int x, int y, std::vector<int> choiceAtPosition, const juce::StringArray& names,
                   Side side, const juce::String& hint);
    // A slide switch on a choice or on/off parameter, position 0 at the bottom or the left; its hint gives the value too.
    SlideSwitch& slide (const juce::String& id, juce::Point<int> centre, int positions, bool across, float pitch, const juce::String& hint);
    // Lights listing a few choices of a choice parameter, the top-left corner at x, y. choice = firstChoice + row.
    void choiceLamps (const juce::String& id, int x, int y, const juce::StringArray& names, const juce::String& hint,
                      int firstChoice = 0, int width = 56, int rowHeight = 14);
    // A small light that follows something the processor publishes; polled on the editor's timer.
    IndicatorLight& lamp (int x, int y, juce::Colour, std::function<bool()> isLit, int diameter = 12);
    // A row of lights at the given centres (a sequencer's step lights); bit n of the word lights light n.
    void lightRow (std::vector<juce::Point<int>> centres, juce::Colour, std::function<std::uint32_t()> bits, int diameter = 14);
    void patchBay (const PatchBay& layout, std::initializer_list<JackPlace> jacks, bool withHeader = true);
    // Runs on the 20 Hz timer, for anything the product shows that is not a lamp.
    std::function<void()> onTimer;

    // --- Parameters ---
    juce::AudioProcessorValueTreeState& state();
    juce::RangedAudioParameter* parameter (const juce::String& id) const;
    int choiceOf (const juce::String& id) const;
    void setChoice (const juce::String& id, int choice);
    void watch (const juce::String& id, std::function<void (float)> onChange);

    void savePreset() { topBar->presets.askToSave(); }

    StatusBar status;

    // Call last in the product's constructor.
    void finish();

private:
    class Content;
    void timerCallback() override;
    void checkNothingOverlaps();
    int hiddenEnds() const noexcept; // how much of each end the window leaves out

    omega::ProcessorBase& base;
    OmegaLookAndFeel lookAndFeel;
    std::unique_ptr<Content> content;
    double scale = 0.743, originX = 0.0, originY = 0.0, offsetX = cheek, offsetY = 14.0;

    std::vector<std::unique_ptr<juce::Component>> customs;
    std::vector<std::unique_ptr<PanelKnob>> knobs;
    std::vector<std::unique_ptr<LedButton>> leds;
    std::vector<std::unique_ptr<ButtonPulse>> pulses;
    std::vector<std::unique_ptr<juce::ParameterAttachment>> watchers;
    std::vector<std::unique_ptr<ThreeWaySwitch>> switches;
    std::vector<std::unique_ptr<IndicatorLight>> lamps;
    std::vector<std::unique_ptr<ChoiceLamps>> choiceLampSets;
    std::vector<std::function<bool()>> lampStates;
    std::vector<std::unique_ptr<juce::Component>> lightRows;
    std::unique_ptr<PatchPanel> patchArea;
    std::unique_ptr<TopBar> topBar;
    juce::StringArray overlapReport;
    juce::Rectangle<int> bayBounds;
    bool insideAnother = false;
};
} // namespace omega::ui
