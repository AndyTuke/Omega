#include "UI/RackEditor.h"
#include "Plugin/InstrumentRegistry.h"
#include "UI/RackCableModel.h"
#include "UI/RackControls.h"
#include "UI/RackMixerPage.h"
#include "UI/RackTransportControls.h"

#include <UI/EditorBase.h>
#include <UI/OmegaLookAndFeel.h>
#include <UI/PanelControls.h>
#include <UI/PatchPanel.h>
#include <UI/TopBar.h>
#include <UI/Theme.h>

#include <array>
#include <cmath>
#include <utility>

namespace omega::rack
{
using namespace omega::ui;

namespace
{
// Reference pixels (docs/rack/design-ui.md).
constexpr int width = size::panelWidth, cheek = size::cheek;
constexpr int barHeight = size::topBarHeight, statusHeight = size::statusHeight, rackPanelHeight = 200;
constexpr int railHeight = 32, panelHeight = size::panelHeight, plateHeight = 64, bottomRailHeight = 16;
constexpr int editorHeight = size::editorHeight; // an instrument editor's whole height, status strip included
constexpr int pinnedHeight = barHeight + rackPanelHeight + statusHeight;
constexpr int fitHeight = pinnedHeight + railHeight + panelHeight + bottomRailHeight; // one whole slot in view
constexpr double minZoom = 0.5, maxZoom = 2.0;
constexpr int zoomSteps[] = { 50, 60, 70, 80, 90, 100, 110, 125, 150, 175, 200 };

const juce::Identifier zoomProperty { "zoom" }, fitProperty { "fit" }, scrollProperty { "scroll" }, pageProperty { "page" }, mixerScrollProperty { "mixerScroll" },
    widthProperty { "width" }, heightProperty { "height" };
juce::Identifier foldProperty (int slot) { return juce::Identifier ("fold" + RackProcessor::slotName (slot)); }

// "a DFAM", "a Mother-32": for sentences.
juce::String aName (const omega::ProductInfo& info)
{
    const auto name = juce::String (omega::shortName (info));
    // Initials are read out letter by letter: "an SDS-3".
    const bool initials = name.length() > 1 && juce::CharacterFunctions::isUpperCase (name[1]);
    return (juce::String (initials ? "AEFHILMNORSX" : "AEIOU").containsChar (name[0]) ? "an " : "a ") + name;
}

juce::String theName (const omega::ProductInfo& info)
{
    return "the " + juce::String (omega::shortName (info));
}

void drawRail (juce::Graphics& g, juce::Rectangle<float> r) { OmegaLookAndFeel::drawRail (g, r); }

// The instruments in a column for each kind; an item's number is its place in instrumentTypes(), from 1. To add one: every
// kind, and one with no slot left says so. To change one (its type id given): only what can go in the same slot.
juce::PopupMenu deviceMenu (const RackProcessor& rack, const juce::String& currentTypeId = {})
{
    juce::PopupMenu menu;
    const auto& types = instrumentTypes();
    const auto* current = findInstrument (currentTypeId);
    const char* headings[InstrumentType::numKinds] = { "Drum machines", "Synths", "Sequencers" };
    bool first = true;
    for (int kind = 0; kind < InstrumentType::numKinds; ++kind)
    {
        const bool sequencer = kind == InstrumentType::sequencers;
        if (current != nullptr && (current->kind == InstrumentType::sequencers) != sequencer)
            continue;
        const bool full = current == nullptr && rack.freeSlotFor (sequencer) < 0;
        if (! std::exchange (first, false))
            menu.addColumnBreak();
        menu.addSectionHeader (juce::String (headings[kind]) + (full ? " (all " + juce::String (sequencer ? numSequencerSlots : numChannels) + " slots full)" : juce::String()));
        for (size_t i = 0; i < types.size(); ++i)
            if (types[i].kind == kind)
                menu.addItem ((int) i + 1, juce::String (omega::shortName (*types[i].info)), ! full && &types[i] != current, &types[i] == current);
    }
    return menu;
}

// The rack's own jacks for the rack panel to draw: OUT 1 to 8, inputs only. Their cables are the cable
// layer's (RackCableModel); this only gives the panel jacks to draw.
class RackJacks : public CableModel
{
public:
    explicit RackJacks (const omega::PatchBay& l) : layout (l) {}
    int numInputs() const override { return layout.numInputs(); }
    int numOutputs() const override { return 0; }
    const omega::JackDef& input (int i) const override { return layout.input (i); }
    const omega::JackDef& output (int o) const override { return layout.output (o); }
    int bayOfInput (int) const override { return rackJacks; }
    int bayOfOutput (int) const override { return rackJacks; }
    int choice (int) const override { return normalled; }
    void setChoice (int, int) override {}
    int link (int) const override { return -1; }
    void setLink (int, int) override {}
    int order (int) const override { return 0; }
    void setOrder (int, int) override {}
    std::optional<juce::Colour> colour (int) const override { return std::nullopt; }
    void setColour (int, std::optional<juce::Colour>) override {}

private:
    const omega::PatchBay& layout;
};

// ---------------------------------------------------------------- The rack panel

// OUT 1 to 8, the mixer and (later) the macros: 1500 x 200, drawn as one more Omega panel.
class RackPanel : public juce::Component
{
public:
    RackPanel (RackProcessor& r, StatusBar& s)
        : rack (r), status (s), jackModel (r.rackJackLayout()), jacks (jackModel, s)
    {
        jacks.setJacksOnly (true);
        jacks.setBounds (0, 0, width, rackPanelHeight);
        for (int n = 0; n < numChannels; ++n)
            jacks.placeInput (n, { stripX (n) - column, 56 }); // over LEVEL
        addAndMakeVisible (jacks);

        for (int n = 0; n < numChannels; ++n)
        {
            const auto prefix = "mix." + juce::String (n + 1) + ".";
            knob (prefix + "level", stripX (n) - column, 112, 40);
            knob (prefix + "pan", stripX (n) + column, 112, 40);
            RackControls::place (controls.toggle (prefix + "mute", "MUTE", colour::muteLit), stripX (n) - column, 160);
            RackControls::place (controls.toggle (prefix + "solo", "SOLO", colour::soloLit), stripX (n) + column, 160);
            // Over PAN, beside its OUT jack.
            if (rack.hasOwnOutputs())
                RackControls::place (controls.ownOut (n), stripX (n) + column, 56);
        }
        knob ("master.level", masterX, 100, 56);
    }

    static int stripX (int n) { return 100 + 120 * n; }
    static constexpr int column = 28; // a strip's two columns, either side of its centre: OUT, LEVEL, MUTE; OWN OUT, PAN, SOLO
    PatchPanel& jackPanel() noexcept { return jacks; }

    void paint (juce::Graphics& g) override
    {
        OmegaLookAndFeel::drawPanelBackdrop (g, width, rackPanelHeight, cheek);

        for (int n = 0; n < numChannels; ++n)
        {
            const int x = stripX (n);
            g.setColour (colour::text);
            printText (g, "LEVEL", x - column, 84, size::mixerLabelFont);
            printText (g, "PAN", x + column, 84, size::mixerLabelFont);
            const auto* p = rack.instrument (n);
            g.setColour (colour::textDim);
            printText (g, p != nullptr ? panelName (p->getProductInfo()) : juce::String ("-"), x, 186, size::mixerCaptionFont, false);
        }

        g.setColour (colour::text);
        printText (g, "MASTER", masterX, 30, size::labelFont);
        printText (g, "LEVEL", masterX, 64, size::mixerLabelFont);
        for (const float x : { 1000.0f, 1120.0f })
            g.drawLine (x, 24.0f, x, 176.0f, size::dividerWidth);

        // The macro area holds the panel's title until the macros arrive (R5).
        OmegaLookAndFeel::drawPanelTitle (g, RackProcessor::product.panelTitle, RackProcessor::product.panelLine1, RackProcessor::product.panelLine2, { 1160, 56 }, 1298, 104);
        art::paintShadows (g, *this);
    }

private:
    static constexpr int masterX = 1060;

    void knob (const juce::String& id, int x, int y, int diameter) { controls.knob (id).setBounds (PanelKnob::boundsFor ({ x, y }, diameter)); }

    RackProcessor& rack;
    StatusBar& status;
    RackJacks jackModel;
    PatchPanel jacks;
    RackControls controls { *this, rack, status };
};

// ---------------------------------------------------------------- Adding a device

// The last row of the column: a rail and a plate with the list of devices. It stands for no slot of its own; what is chosen
// goes in the lowest free slot of its kind.
class AddPlate : public juce::Component
{
public:
    static constexpr int wantedHeight = railHeight + plateHeight;

    AddPlate (RackProcessor& r, StatusBar& bar, std::function<void (int slot)> added) : rack (r), status (bar), onAdded (std::move (added)), choose ({}, bar)
    {
        choose.drawFace = [] (juce::Graphics& g, juce::Rectangle<float> r)
        {
            g.setColour (colour::accent);
            g.setFont (panelFont (size::titleFont));
            g.drawText ("CHOOSE A DEVICE", r, juce::Justification::centred, false);
            g.setColour (colour::textDim);
            g.drawText ("v", r.removeFromRight (24.0f), juce::Justification::centred, false);
        };
        choose.setHint ([this]
        {
            int sounds = 0, sequencers = 0;
            for (int s = 0; s < numSlots; ++s)
                if (rack.instrument (s) != nullptr)
                    ++(isSequencerSlot (s) ? sequencers : sounds);
            return "ADD DEVICE:  " + juce::String (sounds) + " of " + juce::String (numChannels) + " sound sources, " + juce::String (sequencers) + " of "
                   + juce::String (numSequencerSlots) + " sequencers  |  click to add another from the list";
        });
        choose.onClick = [this] { showList(); };
        choose.setBounds (TopBar::selectorBounds (plateHeight).translated (0, railHeight));
        addAndMakeVisible (choose);
    }

    void paint (juce::Graphics& g) override
    {
        {
            juce::Graphics::ScopedSaveState state (g);
            g.setOrigin (0, railHeight);
            OmegaLookAndFeel::drawPanelBackdrop (g, width, plateHeight, cheek);
        }
        art::paintShadows (g, *this);
        drawRail (g, { 0.0f, 0.0f, (float) width, (float) railHeight });
        g.setFont (panelFont (size::titleFont));
        g.setColour (colour::textDim);
        g.drawText ("ADD DEVICE", 96, 0, 400, railHeight, juce::Justification::centredLeft, false);
    }

private:
    void showList()
    {
        juce::Component::SafePointer<AddPlate> safe (this); // the window can close while the list is open
        deviceMenu (rack).showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&choose), [safe] (int result)
        {
            const auto& all = instrumentTypes();
            if (safe == nullptr || result <= 0 || result > (int) all.size())
                return;
            const auto& type = all[(size_t) result - 1];
            const int slot = safe->rack.freeSlotFor (type.kind == InstrumentType::sequencers);
            if (slot < 0)
                return; // the host filled the rack while the list was open
            safe->rack.setInstrument (slot, type.info->typeId);
            if (safe == nullptr)
                return;
            safe->onAdded (slot);
            safe->status.show ("Slot " + RackProcessor::slotName (slot) + ": " + panelName (*type.info) + " loaded");
        });
    }

    RackProcessor& rack;
    StatusBar& status;
    std::function<void (int slot)> onAdded;
    BarButton choose;
};

// ---------------------------------------------------------------- One slot: its header rail and its panel

class SlotView : public juce::Component
{
public:
    SlotView (RackProcessor& r, int slotIndex, StatusBar& bar, std::function<void()> layoutChanged)
        : rack (r), slot (slotIndex), status (bar), onLayoutChanged (std::move (layoutChanged)),
          fold ({}, bar), midi ({}, bar), change ("CHANGE", bar), remove ("REMOVE", bar)
    {
        holder.setInterceptsMouseClicks (false, true);
        addChildComponent (holder);
        for (auto* b : { &fold, &midi, &change, &remove })
            addChildComponent (*b);

        fold.drawFace = [this] (juce::Graphics& g, juce::Rectangle<float> r)
        {
            // A triangle: pointing down while the panel shows, right while folded.
            const auto c = r.getCentre();
            const float a = size::foldArrow;
            juce::Path t;
            if (folded)
                t.addTriangle (c.x - 3.5f * a, c.y - 5.0f * a, c.x - 3.5f * a, c.y + 5.0f * a, c.x + 4.5f * a, c.y);
            else
                t.addTriangle (c.x - 5.0f * a, c.y - 3.5f * a, c.x + 5.0f * a, c.y - 3.5f * a, c.x, c.y + 4.5f * a);
            g.setColour (colour::textDim);
            g.fillPath (t);
        };
        fold.onClick = [this] { setFolded (! folded); };
        fold.setHint ([this]
        {
            const auto* p = rack.instrument (slot);
            const auto name = p != nullptr ? panelName (p->getProductInfo()) : juce::String();
            return folded ? prefix() + "folded  |  click to show the " + name + " panel"
                          : prefix() + "shown  |  click to fold the " + name + " panel away; its cables to other slots stay";
        });

        midi.onClick = [this] { showMidiMenu(); };
        midi.onWheel = [this] (int direction) { rack.setMidiChannel (slot, juce::jlimit (0, 16, rack.midiChannel (slot) + direction)); };
        midi.setHint ([this]
        {
            const int channel = rack.midiChannel (slot);
            return "SLOT " + RackProcessor::slotName (slot) + " MIDI:  " + (channel == 0 ? juce::String ("all channels") : "channel " + juce::String (channel))
                   + "  |  click to choose the channel this slot plays, scroll to step";
        });

        change.onClick = [this] { showChangeMenu(); };
        change.setHint ([this] { return prefix() + currentName() + "  |  click to put another instrument here (asks first)"; });
        remove.onClick = [this] { confirm ({}); };
        remove.setHint ([this] { return prefix() + currentName() + "  |  click to take it out of the rack (asks first)"; });

        refresh();
    }

    ~SlotView() override
    {
        closeEditor();
    }

    // The rack changed: a new instrument gets its panel, an old one's panel goes.
    void refresh()
    {
        auto* p = rack.instrument (slot);
        if (p != shownFor)
        {
            closeEditor();
            shownFor = p;
            if (p != nullptr)
            {
                editor.reset (p->createEditorAndMakeActive());
                if (editor != nullptr)
                {
                    if (auto* base = dynamic_cast<omega::EditorBase*> (editor.get()))
                    {
                        base->showInside (status);
                        selector = base->presetSelector(); // its preset selector goes on the rail, clear of the panel
                        if (selector != nullptr)
                            addChildComponent (*selector);
                    }
                    editor->setBounds (0, 0, width, editorHeight);
                    holder.addAndMakeVisible (*editor);
                }
            }
        }

        const int channel = rack.midiChannel (slot);
        midi.setText (channel == 0 ? juce::String ("MIDI ALL") : "MIDI " + juce::String (channel));
        const bool loaded = p != nullptr;
        fold.setVisible (loaded);
        midi.setVisible (loaded); // the channel is chosen once something is loaded
        change.setVisible (loaded);
        remove.setVisible (loaded);
        resized();
        repaint();
    }

    int wantedHeight() const { return railHeight + (folded ? 0 : panelHeight); }

    bool isFolded() const noexcept { return folded; }
    bool isLoaded() const noexcept { return shownFor != nullptr; }
    void setFolded (bool f)
    {
        if (f == folded)
            return;
        folded = f;
        rack.setWindowSetting (foldProperty (slot), folded);
        fold.repaint();
        resized();
        if (onLayoutChanged)
            onLayoutChanged();
    }

    PatchPanel* patchArea() const
    {
        auto* base = dynamic_cast<omega::EditorBase*> (editor.get());
        return base != nullptr ? base->patchPanel() : nullptr;
    }

    void resized() override
    {
        fold.setBounds (52, 5, 22, 22);
        // Left of x 600: a folded slot's plugs sit on the rail from there on (docs/rack/design-ui.md).
        midi.setBounds (260, 5, 90, 22);
        change.setBounds (360, 5, 80, 22);
        remove.setBounds (450, 5, 80, 22);
        if (selector != nullptr)
        {
            selector->setBounds (TopBar::selectorBounds (railHeight));
            selector->setVisible (! folded); // folded, the plugs of its cables are here
        }
        holder.setBounds (0, railHeight, width, panelHeight);
        holder.setVisible (shownFor != nullptr && ! folded);
    }

    void paint (juce::Graphics& g) override
    {
        drawRail (g, { 0.0f, 0.0f, (float) width, (float) railHeight });
        g.setColour (colour::text);
        g.setFont (panelFont (size::railNumberFont));
        g.drawText (RackProcessor::slotName (slot), 79, 0, 20, railHeight, juce::Justification::centredLeft, false);
        g.setFont (panelFont (size::titleFont));
        g.setColour (colour::text);
        g.drawText (currentName(), 96, 0, 400, railHeight, juce::Justification::centredLeft, false);
    }

private:
    juce::String prefix() const { return "SLOT " + RackProcessor::slotName (slot) + ":  "; }
    juce::String currentName() const { return shownFor != nullptr ? panelName (shownFor->getProductInfo()) : juce::String(); }

    void showMidiMenu()
    {
        const int current = rack.midiChannel (slot);
        juce::PopupMenu menu;
        menu.addSectionHeader ("Slot " + RackProcessor::slotName (slot) + " plays MIDI from");
        menu.addItem (1, "All channels", true, current == 0);
        for (int c = 1; c <= 16; ++c)
        {
            if (c == 9)
                menu.addColumnBreak();
            menu.addItem (c + 1, "Channel " + juce::String (c), true, current == c);
        }
        juce::Component::SafePointer<SlotView> safe (this); // the window can close while the menu is open
        menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&midi), [safe] (int result)
        {
            if (safe != nullptr && result > 0)
                safe->rack.setMidiChannel (safe->slot, result - 1);
        });
    }

    void showChangeMenu()
    {
        auto menu = deviceMenu (rack, shownFor != nullptr ? juce::String (shownFor->getProductInfo().typeId) : juce::String());
        juce::Component::SafePointer<SlotView> safe (this); // the window can close while the menu is open
        menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&change), [safe] (int result)
        {
            const auto& all = instrumentTypes();
            if (safe != nullptr && result > 0 && result <= (int) all.size())
                safe->confirm (all[(size_t) result - 1].info);
        });
    }

    // Replace (with `with`) or empty (with nullptr) the slot, after asking: the instrument's settings go.
    void confirm (const omega::ProductInfo* with)
    {
        if (shownFor == nullptr)
            return;
        int toOthers = 0;
        for (const auto& c : rack.getCables())
            if (c.fromSlot == slot || c.toSlot == slot)
                ++toOthers;

        const auto& info = shownFor->getProductInfo();
        const auto n = RackProcessor::slotName (slot);
        const auto question = with != nullptr ? "Replace " + theName (info) + " in slot " + n + " with " + aName (*with) + "?"
                                              : "Remove " + theName (info) + " from slot " + n + "?";
        const auto lost = toOthers == 0 ? juce::String ("Its settings will be lost.")
                                        : "Its settings and its " + juce::String (toOthers) + (toOthers == 1 ? " cable" : " cables")
                                              + " to other slots will be lost.";
        const juce::String typeId = with != nullptr ? juce::String (with->typeId) : juce::String();

        juce::AlertWindow::showAsync (juce::MessageBoxOptions()
                                          .withIconType (juce::MessageBoxIconType::QuestionIcon)
                                          .withTitle (question)
                                          .withMessage (lost + " Save a preset first to keep them.")
                                          .withButton (juce::String (with != nullptr ? "Replace" : "Remove"), 1)
                                          .withButton ("Cancel", 0)
                                          .withAssociatedComponent (this),
                                      [safe = juce::Component::SafePointer<SlotView> (this), typeId] (int result)
                                      {
                                          if (safe == nullptr || result != 1)
                                              return;
                                          safe->rack.setInstrument (safe->slot, typeId);
                                          if (typeId.isEmpty())
                                              safe->status.show ("Slot " + RackProcessor::slotName (safe->slot) + " emptied");
                                      });
    }

    RackProcessor& rack;
    const int slot;
    StatusBar& status;
    std::function<void()> onLayoutChanged;
    BarButton fold, midi, change, remove;
    juce::Component holder; // shows the panel above its status strip
    std::unique_ptr<juce::AudioProcessorEditor> editor;
    juce::Component::SafePointer<juce::Component> selector; // the editor's
    omega::SynthProcessor* shownFor = nullptr;

    // Deleting an editor does not tell its processor (JUCE leaves that to whoever hosts it), and a
    // retired instrument is only freed once it has no editor (RackProcessor::freeWhatAudioHasLeft).
    void closeEditor()
    {
        if (editor != nullptr && shownFor != nullptr)
            shownFor->editorBeingDeleted (editor.get());
        editor.reset();
    }
    bool folded = false;
};

// The column of slots, and the rail under the last one.
class Stack : public juce::Component
{
public:
    void paint (juce::Graphics& g) override
    {
        g.fillAll (colour::window);
        drawRail (g, { 0.0f, (float) (getHeight() - bottomRailHeight), (float) width, (float) bottomRailHeight });
    }

    // One walnut strip down each side of the whole column, over the slots' rails, panels and the
    // ADD DEVICE plate: a rack's cheeks run unbroken, whatever is in it.
    void paintOverChildren (juce::Graphics& g) override
    {
        const float h = (float) getHeight();
        art::wood (g, { 0.0f, 0.0f, (float) cheek, h }, true, 0.0f);
        art::wood (g, { (float) (width - cheek), 0.0f, (float) cheek, h }, false, 0.0f);
    }
};

// The slots' viewport: the wheel scrolls, Ctrl and the wheel zooms, and every scroll is reported.
class ScrollArea : public juce::Viewport
{
public:
    std::function<void (int y)> onScrolled;
    std::function<void (int direction, juce::Point<int> screenPosition)> onZoomWheel;

    void visibleAreaChanged (const juce::Rectangle<int>& area) override
    {
        if (onScrolled)
            onScrolled (area.getY());
    }

    void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel) override
    {
        if (e.mods.isCommandDown() && onZoomWheel)
        {
            if (wheel.deltaY != 0.0f)
                onZoomWheel (wheel.deltaY > 0.0f ? 1 : -1, e.getScreenPosition());
            return;
        }
        wheelScroll::noteScrolled(); // controls the pointer passes over now let the wheel scroll on
        juce::Viewport::mouseWheelMove (e, wheel);
    }
};
} // namespace

// ---------------------------------------------------------------- The window's content

// Everything in the window, in reference pixels; RackEditor scales it by the zoom.
class RackEditor::Content : public juce::Component, private juce::Timer
{
public:
    explicit Content (RackProcessor& r)
        : rack (r), mixerButton ("MIXER", status), transportControls (r, status), presetBar (r.getPresets(), status), zoomOut ("-", status), zoomReadout ({}, status),
          zoomIn ("+", status), zoomFit ("FIT", status), addPlate (r, status, [this] (int slot) { showNew (slot); }), rackPanel (r, status), cableModel (r), layer (cableModel, status), mixerPage (r, status)
    {
        const auto settings = rack.getWindowSettings();
        for (int s = 0; s < numSlots; ++s)
        {
            slots[(size_t) s] = std::make_unique<SlotView> (rack, s, status, [this] { layoutStack(); });
            slots[(size_t) s]->setFolded (settings.getProperty (foldProperty (s), false));
            stack.addChildComponent (*slots[(size_t) s]); // layoutStack shows the ones in use
        }

        stack.addChildComponent (addPlate);

        viewport.setViewedComponent (&stack, false);
        viewport.setScrollBarsShown (false, false, true, false);
        viewport.onScrolled = [this] (int y) { scrolled (y); };
        addAndMakeVisible (viewport);
        addAndMakeVisible (rackPanel);

        layer.setCablesOnly (true);
        layer.onJacksRebuilt = [this] { placeJacks(); };
        layer.onDragMoved = [this] (juce::Point<int> at)
        {
            dragAt = at;
            if (! isTimerRunning())
                startTimerHz (60);
        };
        layer.onDragEnded = [this]
        {
            stopTimer();
            restingOn = -1;
        };
        // A cable between slots is cut off at the edge of the slots' view; one to an OUT jack is not.
        layer.ropeArea = [this] (int lead) { return inSlots (lead) ? slotsArea() : layer.getLocalBounds(); };
        layer.plugArea = [this] (bool isOutput, int index)
        {
            const int bay = isOutput ? cableModel.bayOfOutput (index) : cableModel.bayOfInput (index);
            return bay == rackJacks ? layer.getLocalBounds() : slotsArea();
        };
        addAndMakeVisible (layer);

        mixerArea.setViewedComponent (&mixerPage, false);
        mixerArea.setScrollBarsShown (false, false, true, false);
        mixerArea.onScrolled = [this] (int y) { if (ready) rack.setWindowSetting (mixerScrollProperty, y); };
        addChildComponent (mixerArea);
        mixerButton.onClick = [this] { showMixer (! mixerShown); };
        mixerButton.setHint ([this] { return mixerShown ? juce::String ("MIXER:  open  |  click to go back to the devices (Ctrl and M, or Esc)")
                                                        : juce::String ("MIXER:  closed  |  click for the mixer and effects (Ctrl and M)"); });
        addAndMakeVisible (mixerButton);

        addAndMakeVisible (transportControls);
        addAndMakeVisible (presetBar);
        for (auto* b : { &zoomOut, &zoomReadout, &zoomIn, &zoomFit })
            addAndMakeVisible (*b);
        const auto zoomHint = [this] (const char* action) { return "ZOOM:  " + zoomReadout.getName() + "  |  " + action; };
        zoomOut.setHint ([zoomHint] { return zoomHint ("click to zoom out (Ctrl and -, or Ctrl and the wheel)"); });
        zoomIn.setHint ([zoomHint] { return zoomHint ("click to zoom in (Ctrl and =, or Ctrl and the wheel)"); });
        zoomFit.setHint ([zoomHint] { return zoomHint ("click for the largest size that shows one whole panel; it follows the window (Ctrl and 0)"); });
        zoomReadout.setHint ([zoomHint] { return zoomHint ("click to choose a size, scroll to step"); });
        addAndMakeVisible (status);

        layoutStack();
        viewport.setViewPosition (0, (int) settings.getProperty (scrollProperty, 0));
        showMixer (settings.getProperty (pageProperty, juce::String()).toString() == mixerPageName);
    }

    // The mixer page in place of the slots, the rack panel and the cables, or those again. Not while a cable is dragged.
    bool isMixerShown() const noexcept { return mixerShown; }
    void showMixer (bool show)
    {
        if (isTimerRunning())
            return;
        mixerShown = show;
        for (auto* c : std::initializer_list<juce::Component*> { &viewport, &rackPanel, &layer })
            c->setVisible (! show);
        mixerArea.setVisible (show);
        mixerPage.setRunning (show);
        mixerButton.setLit (show);
        rack.setWindowSetting (pageProperty, show ? juce::String (mixerPageName) : juce::String());
    }

    ~Content() override
    {
        stopTimer();
        layer.onDragMoved = nullptr;
        layer.onDragEnded = nullptr;
        layer.onJacksRebuilt = nullptr;
        layer.ropeArea = nullptr;
        layer.plugArea = nullptr;
    }

    void setZoomWheel (std::function<void (int direction, juce::Point<int> screenPosition)> f)
    {
        viewport.onZoomWheel = f;
        mixerArea.onZoomWheel = std::move (f);
    }

    // Where the slots, or the mixer page if it is open, are scrolled to; and where they are in this component.
    int scrollY() const { return shownArea().getViewPositionY(); }
    void scrollTo (int y) { shownArea().setViewPosition (0, juce::jmax (0, y)); }
    juce::Rectangle<int> shownBounds() const { return shownArea().getBounds(); }

    void setZoomText (bool fit, double zoom)
    {
        const auto percent = juce::String (juce::roundToInt (zoom * 100.0)) + "%";
        zoomReadout.setName (fit ? "fit, " + percent : percent);
        zoomReadout.setText (fit ? "FIT " + percent : percent);
    }

    // The rack's contents changed: the cable model first (new jacks), then the slots, then the jacks' places.
    void rackChanged()
    {
        // Read before rebuilding: a host load that lands during the rebuild is not claimed as seen.
        const auto seen = rack.contentsGenerationNow();
        cableModel.refresh();
        for (auto& s : slots)
            if (s != nullptr)
                s->refresh();
        layoutStack();
        rackPanel.repaint();
        mixerPage.refresh();
        rack.windowCaughtUp (seen);
    }

    void resized() override
    {
        const int h = getHeight();
        mixerButton.setBounds (52, 7, 90, 26);
        transportControls.setBounds (158, 7, RackTransportControls::wantedWidth, RackTransportControls::wantedHeight);
        presetBar.setBounds (TopBar::selectorBounds (barHeight));
        zoomOut.setBounds (1010, 7, 26, 26);
        zoomReadout.setBounds (1042, 7, 70, 26);
        zoomIn.setBounds (1118, 7, 26, 26);
        zoomFit.setBounds (1150, 7, 40, 26);

        const int stackHeight = juce::jmax (0, h - pinnedHeight);
        viewport.setBounds (0, barHeight, width, stackHeight);
        rackPanel.setBounds (0, barHeight + stackHeight, width, rackPanelHeight);
        status.setBounds (12, h - statusHeight, width - 24, statusHeight);
        layer.setBounds (0, barHeight, width, stackHeight + rackPanelHeight);
        placeJacks();

        const int pageRoom = juce::jmax (0, h - barHeight - statusHeight);
        mixerPage.setRoom (pageRoom);
        mixerArea.setBounds (0, barHeight, width, pageRoom);
        if (! ready)
        {
            mixerArea.setViewPosition (0, (int) rack.getWindowSettings().getProperty (mixerScrollProperty, 0));
            ready = true;
        }
    }

    void paint (juce::Graphics& g) override
    {
        g.fillAll (colour::window);
        TopBar::paintBar (g, width);
    }

private:
    // While a cable is dragged: near the top or bottom edge of the slots they scroll, faster nearer
    // the edge; resting on a folded slot's rail shows that slot's panel.
    void timerCallback() override
    {
        constexpr int edge = size::dragScrollEdge;
        constexpr float fastest = size::dragScrollSpeed / 60.0f; // reference pixels a tick at 60 Hz
        const int h = viewport.getHeight();
        const int y = viewport.getLocalPoint (&layer, dragAt).y;
        float speed = 0.0f;
        if (y < edge)
            speed = -fastest * (float) juce::jmin (edge, edge - y) / (float) edge;
        else if (y >= h - edge && y < h) // never over the rack panel, where the OUT jacks are
            speed = fastest * (float) (y - (h - edge)) / (float) edge;
        if (speed != 0.0f)
            scrollTo (scrollY() + juce::roundToInt (speed));

        const auto inStack = stack.getLocalPoint (&layer, dragAt);
        int railUnder = -1;
        if (y >= 0 && y < h)
            for (int s = 0; s < numSlots; ++s)
            {
                const auto& view = *slots[(size_t) s];
                if (view.isVisible() && view.isFolded() && view.getBounds().withHeight (railHeight).contains (inStack))
                    railUnder = s;
            }
        if (railUnder != restingOn)
        {
            restingOn = railUnder;
            restingSince = juce::Time::getMillisecondCounter();
        }
        else if (restingOn >= 0 && juce::Time::getMillisecondCounter() - restingSince >= (juce::uint32) timing::dragUnfoldMs)
        {
            slots[(size_t) restingOn]->setFolded (false);
            restingOn = -1;
        }
    }

    // The sequencers, then the sound sources they play, then one ADD DEVICE plate until there is no room for either: never a
    // column of empty slots (owner 2026-12-23).
    void layoutStack()
    {
        for (auto& s : slots)
            if (s == nullptr)
                return; // still being built
        int y = 0;
        for (int i = 0; i < numSlots; ++i)
        {
            auto& view = *slots[(size_t) ((i + numChannels) % numSlots)];
            view.setVisible (view.isLoaded());
            if (! view.isLoaded())
                continue;
            view.setBounds (0, y, width, view.wantedHeight());
            y += view.wantedHeight();
        }
        const bool room = rack.freeSlotFor (false) >= 0 || rack.freeSlotFor (true) >= 0;
        addPlate.setVisible (room);
        if (room)
        {
            addPlate.setBounds (0, y, width, AddPlate::wantedHeight);
            y += AddPlate::wantedHeight;
        }
        stack.setSize (width, y + bottomRailHeight);
        placeJacks();
    }

    // A device just added: open, with its rail at the top of the view.
    void showNew (int slot)
    {
        auto& view = *slots[(size_t) slot];
        view.setFolded (false);
        scrollTo (view.getY());
    }

    void scrolled (int y)
    {
        // Cables with both ends in the slots move with them; the rest swing to their new places.
        const juce::Point<float> delta (0.0f, (float) (lastScroll - y));
        lastScroll = y;
        rack.setWindowSetting (scrollProperty, y);
        placeJacks (delta);
    }

    juce::Rectangle<int> slotsArea() const { return { 0, 0, width, viewport.getHeight() }; }

    bool inSlots (int lead) const
    {
        if (cableModel.bayOfInput (cableModel.inputOf (lead)) == rackJacks)
            return false;
        const int source = cableModel.choice (lead) - CableModel::firstOutput;
        return source >= 0 && source < cableModel.numOutputs() && cableModel.bayOfOutput (source) != rackJacks;
    }

    // Puts every jack of the cable layer over the jack its panel draws. A jack in a folded slot sits
    // on the slot's rail and cannot be grabbed; nor can one scrolled out of view.
    void placeJacks (juce::Point<float> delta = {})
    {
        if (layer.getHeight() <= 0 || slots.back() == nullptr)
            return;
        const int visibleHeight = viewport.getHeight();
        for (int s = 0; s < numSlots; ++s)
        {
            auto& view = *slots[(size_t) s];
            auto* own = view.patchArea();
            auto* p = rack.instrument (s);
            if (own == nullptr || p == nullptr)
                continue;
            const auto& bay = p->patchBay();
            constexpr int foldedLeft = 610, foldedRight = 1450; // docs/rack/design-ui.md
            const int railY = layer.getLocalPoint (&view, juce::Point<int> (0, railHeight / 2)).y;
            const auto place = [&] (juce::Point<int> c, bool isInput, int flat)
            {
                if (view.isFolded())
                    c = { foldedLeft + c.x * (foldedRight - foldedLeft) / width, railY }; // clear of the rail's buttons, in the panel's order
                const bool inView = c.y >= 0 && c.y < visibleHeight;
                const bool grabbable = ! view.isFolded() && inView;
                // Over a folded slot's rail the plugs say why they cannot be moved.
                const auto& jack = isInput ? cableModel.input (flat) : cableModel.output (flat);
                const auto reason = view.isFolded() && inView
                                        ? cableModel.bayName (s) + " is folded: " + juce::String (jack.label) + ". Show the panel to move this cable"
                                        : juce::String();
                if (isInput)
                {
                    layer.placeInput (flat, c);
                    layer.setInputGrabbable (flat, grabbable, reason);
                }
                else
                {
                    layer.placeOutput (flat, c);
                    layer.setOutputGrabbable (flat, grabbable, reason);
                }
            };
            for (int i = 0; i < bay.numInputs(); ++i)
                if (const int flat = cableModel.flatInput (s, i); flat >= 0)
                    place (layer.getLocalPoint (own, own->inputCentre (i)), true, flat);
            for (int o = 0; o < bay.numOutputs(); ++o)
                if (const int flat = cableModel.flatOutput (s, o); flat >= 0 && ! bay.output (o).hidden)
                    place (layer.getLocalPoint (own, own->outputCentre (o)), false, flat);
        }

        auto& outJacks = rackPanel.jackPanel();
        for (int n = 0; n < numChannels; ++n)
            if (const int flat = cableModel.flatInput (rackJacks, n); flat >= 0)
            {
                layer.placeInput (flat, layer.getLocalPoint (&outJacks, outJacks.inputCentre (n)));
                layer.setInputGrabbable (flat, true);
            }

        layer.jacksMoved (delta, [this] (int lead) { return inSlots (lead); });
    }

    static constexpr const char* mixerPageName = "mixer"; // in the window's settings
    ScrollArea& shownArea() { return mixerShown ? mixerArea : viewport; }
    const ScrollArea& shownArea() const { return mixerShown ? mixerArea : viewport; }

    RackProcessor& rack;

public:
    StatusBar status;
    BarButton mixerButton;
    RackTransportControls transportControls;

private:
    PresetBar presetBar;

public:
    BarButton zoomOut, zoomReadout, zoomIn, zoomFit;

private:
    ScrollArea viewport;
    Stack stack;
    std::array<std::unique_ptr<SlotView>, numSlots> slots;
    AddPlate addPlate;
    RackPanel rackPanel;
    RackCableModel cableModel;
    PatchPanel layer;
    RackMixerPage mixerPage;
    ScrollArea mixerArea; // shows it
    bool mixerShown = false, ready = false; // ready: laid out once, its scroll put back
    int lastScroll = 0;
    juce::Point<int> dragAt;     // the dragged plug, in the layer
    int restingOn = -1;          // the folded slot whose rail the dragged plug rests on
    juce::uint32 restingSince = 0;
};

// ---------------------------------------------------------------- The window

namespace
{
double widthFit (int windowWidth) { return juce::jlimit (minZoom, maxZoom, (double) windowWidth / (double) width); }
double fitZoom (int windowWidth, int windowHeight)
{
    return juce::jlimit (minZoom, maxZoom, std::min ((double) windowWidth / (double) width, (double) windowHeight / (double) fitHeight));
}
} // namespace

RackEditor::RackEditor (RackProcessor& p)
    : EditorBase (p), rack (p)
{
    // From here nothing the window may hold is freed until it has caught up; JUCE makes this the
    // active editor only after the constructor returns.
    rack.windowOpened();
    const auto seen = rack.contentsGenerationNow();
    setLookAndFeel (&lookAndFeel);
    content = std::make_unique<Content> (p);
    addAndMakeVisible (*content);

    const auto settings = rack.getWindowSettings();
    zoomFits = settings.getProperty (fitProperty, true);
    zoomManual = juce::jlimit (minZoom, maxZoom, (double) settings.getProperty (zoomProperty, 1.0));

    content->zoomOut.onClick = [this] { stepZoom (-1); };
    content->zoomIn.onClick = [this] { stepZoom (1); };
    content->setZoomWheel ([this] (int direction, juce::Point<int> screen) { stepZoom (direction, getLocalPoint (nullptr, screen)); });
    content->zoomFit.onClick = [this] { fit(); };
    content->zoomReadout.onClick = [this] { showZoomMenu(); };
    content->zoomReadout.onWheel = [this] (int direction) { stepZoom (direction); };

    rack.contentsChanged.addChangeListener (this);

    setResizable (true, false);
    setResizeLimits (750, 600, 3000, 2400);
    setSize (juce::jlimit (750, 3000, (int) settings.getProperty (widthProperty, 1200)),
             juce::jlimit (600, 2400, (int) settings.getProperty (heightProperty, 900)));
    setWantsKeyboardFocus (true);
    rack.windowCaughtUp (seen);
}

RackEditor::~RackEditor()
{
    rack.contentsChanged.removeChangeListener (this);
    content.reset();
    setLookAndFeel (nullptr);
    rack.windowClosed();
}

double RackEditor::currentZoom() const
{
    return zoomFits ? fitZoom (getWidth(), getHeight()) : juce::jlimit (minZoom, widthFit (getWidth()), zoomManual);
}

void RackEditor::stepZoom (int direction, juce::Point<int> anchor)
{
    // The place in the slots under the anchor, in the slots' own pixels, to keep under it.
    const auto before = content->getLocalPoint (this, anchor);
    const bool anchored = anchor.x >= 0 && content->shownBounds().contains (before);
    const int stackY = content->scrollY() + before.y - content->shownBounds().getY();

    // The next step up or down from where the zoom is now, never wider than the window.
    const int now = juce::roundToInt (currentZoom() * 100.0);
    int pick = direction > 0 ? zoomSteps[std::size (zoomSteps) - 1] : zoomSteps[0];
    if (direction > 0)
    {
        for (const int s : zoomSteps)
            if (s > now) { pick = s; break; }
    }
    else
    {
        for (auto it = std::rbegin (zoomSteps); it != std::rend (zoomSteps); ++it)
            if (*it < now) { pick = *it; break; }
    }
    setManualZoom (pick / 100.0);

    if (anchored)
    {
        const auto after = content->getLocalPoint (this, anchor);
        content->scrollTo (stackY - (after.y - content->shownBounds().getY()));
    }
}

void RackEditor::setManualZoom (double zoom)
{
    zoomFits = false;
    zoomManual = juce::jlimit (minZoom, widthFit (getWidth()), zoom);
    rack.setWindowSetting (fitProperty, false);
    rack.setWindowSetting (zoomProperty, zoomManual);
    resized();
}

void RackEditor::showZoomMenu()
{
    // Fit, then every step that still fits the window's width; the current one ticked.
    juce::PopupMenu menu;
    const int now = juce::roundToInt (currentZoom() * 100.0);
    menu.addItem (1, "Fit", true, zoomFits);
    menu.addSeparator();
    const int widest = juce::roundToInt (widthFit (getWidth()) * 100.0);
    for (const int s : zoomSteps)
        if (s <= widest)
            menu.addItem (100 + s, juce::String (s) + "%", true, ! zoomFits && s == now);
    juce::Component::SafePointer<RackEditor> safe (this);
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&content->zoomReadout), [safe] (int result)
    {
        if (safe == nullptr || result == 0)
            return;
        if (result == 1)
            safe->fit();
        else
            safe->setManualZoom ((result - 100) / 100.0);
    });
}

void RackEditor::fit()
{
    zoomFits = true;
    rack.setWindowSetting (fitProperty, true);
    resized();
}

void RackEditor::paint (juce::Graphics& g)
{
    g.fillAll (colour::window);
}

void RackEditor::resized()
{
    if (content == nullptr || getWidth() <= 0)
        return;
    const double zoom = currentZoom();
    const int contentHeight = (int) std::floor (getHeight() / zoom + 1.0e-6); // or a FIT that is limited by the height comes out one short
    content->setBounds (0, 0, width, contentHeight);
    content->setTransform (juce::AffineTransform::scale ((float) zoom).translated ((float) (getWidth() - width * zoom) * 0.5f, 0.0f));
    content->setZoomText (zoomFits, zoom);
    rack.setWindowSetting (widthProperty, getWidth());
    rack.setWindowSetting (heightProperty, getHeight());
}

bool RackEditor::keyPressed (const juce::KeyPress& key)
{
    if (key == juce::KeyPress::escapeKey && content->isMixerShown())
    {
        content->showMixer (false);
        return true;
    }
    // In a DAW the Space bar is the DAW's own play key.
    if (key == juce::KeyPress::spaceKey && juce::JUCEApplicationBase::isStandaloneApp())
    {
        if (! std::exchange (spaceHeld, true)) // held down, it repeats
            content->transportControls.toggle();
        return true;
    }
    if (! key.getModifiers().isCommandDown())
        return false;
    const auto c = key.getTextCharacter();
    const int code = key.getKeyCode();
    if (c == '=' || c == '+' || code == '=')
        content->zoomIn.onClick();
    else if (c == '-' || code == '-')
        content->zoomOut.onClick();
    else if (c == '0' || code == '0')
        content->zoomFit.onClick();
    else if (code == 'M' || code == 'm')
        content->mixerButton.onClick();
    else
        return false;
    return true;
}

bool RackEditor::keyStateChanged (bool)
{
    if (! juce::KeyPress::isKeyCurrentlyDown (juce::KeyPress::spaceKey))
        spaceHeld = false;
    return false;
}

void RackEditor::changeListenerCallback (juce::ChangeBroadcaster*)
{
    content->rackChanged();
}
} // namespace omega::rack
