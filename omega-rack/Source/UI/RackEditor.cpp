#include "UI/RackEditor.h"
#include "Plugin/InstrumentRegistry.h"

namespace omega::rack
{
namespace
{
juce::String slotName (int slot) { return slot == rackJacks ? juce::String ("Rack") : "Slot " + juce::String (slot + 1); }
juce::String mixId (int slot, const char* name) { return "mix." + juce::String (slot + 1) + "." + name; }
} // namespace

// An instrument's own panel in a window of its own. Closing it deletes the editor.
class RackEditor::PanelWindow : public juce::DocumentWindow
{
public:
    PanelWindow (RackEditor& owner, omega::SynthProcessor& p, const juce::String& title)
        : DocumentWindow (title, juce::Colours::black, DocumentWindow::closeButton), editor (owner), processor (p)
    {
        setUsingNativeTitleBar (true);
        setContentOwned (p.createEditorAndMakeActive(), true);
        setResizable (true, false);
        centreWithSize (getWidth(), getHeight());
        setVisible (true);
    }
    void closeButtonPressed() override
    {
        // Deletes this window: posted, so it never happens inside its own callback.
        auto& e = editor;
        auto* p = &processor;
        juce::MessageManager::callAsync ([safe = juce::Component::SafePointer<RackEditor> (&e), p]
        {
            if (safe != nullptr)
                safe->panels.erase (p);
        });
    }

private:
    RackEditor& editor;
    omega::SynthProcessor& processor;
};

RackEditor::RackEditor (RackProcessor& p) : EditorBase (p), rack (p)
{
    auto& state = rack.getState();
    for (int s = 0; s < numSlots; ++s)
    {
        auto& r = rows[(size_t) s];
        r.name.setText ("SLOT " + juce::String (s + 1), juce::dontSendNotification);
        r.type.onClick = [this, s] { chooseInstrument (s); };
        r.panel.setButtonText ("Panel");
        r.panel.onClick = [this, s] { openPanel (s); };
        r.midi.onClick = [this, s] { chooseMidi (s); };
        r.level.setSliderStyle (juce::Slider::LinearHorizontal);
        r.level.setTextBoxStyle (juce::Slider::TextBoxRight, false, 64, 20);
        r.pan.setSliderStyle (juce::Slider::LinearHorizontal);
        r.pan.setTextBoxStyle (juce::Slider::TextBoxRight, false, 40, 20);
        r.levelAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (state, mixId (s, "level"), r.level);
        r.panAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (state, mixId (s, "pan"), r.pan);
        r.muteAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (state, mixId (s, "mute"), r.mute);
        r.soloAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (state, mixId (s, "solo"), r.solo);
        for (juce::Component* c : { (juce::Component*) &r.name, (juce::Component*) &r.type, (juce::Component*) &r.panel, (juce::Component*) &r.midi,
                                    (juce::Component*) &r.level, (juce::Component*) &r.pan, (juce::Component*) &r.mute, (juce::Component*) &r.solo })
            addAndMakeVisible (*c);
    }

    master.setSliderStyle (juce::Slider::LinearHorizontal);
    master.setTextBoxStyle (juce::Slider::TextBoxRight, false, 64, 20);
    masterAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (state, "master.level", master);
    addAndMakeVisible (master);

    addCableButton.onClick = [this] { addCable(); };
    removeCableButton.onClick = [this] { removeCable(); };
    cableList.setMultiLine (true);
    cableList.setReadOnly (true);
    for (juce::Component* c : { (juce::Component*) &addCableButton, (juce::Component*) &removeCableButton, (juce::Component*) &cableList })
        addAndMakeVisible (*c);

    rack.contentsChanged.addChangeListener (this);
    setResizable (true, false);
    setSize (900, 640);
    refresh();
}

RackEditor::~RackEditor()
{
    rack.contentsChanged.removeChangeListener (this);
    panels.clear(); // every instrument editor goes before the instruments can
}

void RackEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff141416));
    g.setColour (juce::Colours::white);
    g.setFont (juce::FontOptions (18.0f, juce::Font::bold));
    g.drawText ("OMEGA RACK", 16, 8, 300, 28, juce::Justification::centredLeft);
    g.setColour (juce::Colours::grey);
    g.setFont (juce::FontOptions (12.0f));
    g.drawText ("Temporary window: the rack's own panel comes in the next stage", 16, 34, 600, 18, juce::Justification::centredLeft);
    g.drawText (omega::EditorBase::versionText(), getWidth() - 420, 8, 404, 18, juce::Justification::centredRight);
    g.drawText ("MASTER", 16, getHeight() - 40, 80, 24, juce::Justification::centredLeft);
}

void RackEditor::resized()
{
    int y = 64;
    for (auto& r : rows)
    {
        r.name.setBounds (16, y, 60, 26);
        r.type.setBounds (80, y, 170, 26);
        r.panel.setBounds (256, y, 60, 26);
        r.midi.setBounds (322, y, 80, 26);
        r.level.setBounds (412, y, 220, 26);
        r.pan.setBounds (640, y, 150, 26);
        r.mute.setBounds (798, y, 44, 26);
        r.solo.setBounds (844, y, 44, 26);
        y += 32;
    }
    addCableButton.setBounds (16, y + 8, 140, 26);
    removeCableButton.setBounds (162, y + 8, 140, 26);
    cableList.setBounds (16, y + 40, getWidth() - 32, getHeight() - y - 92);
    master.setBounds (96, getHeight() - 40, 300, 24);
}

void RackEditor::refresh()
{
    closePanelsNotInRack();
    for (int s = 0; s < numSlots; ++s)
    {
        auto& r = rows[(size_t) s];
        auto* p = rack.instrument (s);
        r.type.setButtonText (p != nullptr ? p->getName() : juce::String ("(empty)"));
        r.panel.setEnabled (p != nullptr);
        const int ch = rack.midiChannel (s);
        r.midi.setButtonText (ch == RackProcessor::midiAllChannels ? juce::String ("MIDI all") : "MIDI " + juce::String (ch));
    }
    juce::String text;
    for (const auto& c : rack.getCables())
        text << describe (c) << "\n";
    cableList.setText (text.isEmpty() ? juce::String ("No cables between instruments.") : text, false);
}

void RackEditor::closePanelsNotInRack()
{
    for (auto it = panels.begin(); it != panels.end();)
    {
        bool present = false;
        for (int s = 0; s < numSlots; ++s)
            present = present || rack.instrument (s) == it->first;
        it = present ? std::next (it) : panels.erase (it);
    }
}

void RackEditor::chooseInstrument (int slot)
{
    juce::PopupMenu menu;
    const auto& types = instrumentTypes();
    for (int t = 0; t < (int) types.size(); ++t)
        menu.addItem (t + 1, types[(size_t) t].info->name, true, rack.instrumentType (slot) == types[(size_t) t].info->typeId);
    menu.addSeparator();
    menu.addItem (100, "Empty", true, rack.instrument (slot) == nullptr);
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (rows[(size_t) slot].type), [this, slot] (int result)
    {
        if (result == 100)
            rack.setInstrument (slot, {});
        else if (result > 0)
            rack.setInstrument (slot, instrumentTypes()[(size_t) result - 1].info->typeId);
    });
}

void RackEditor::chooseMidi (int slot)
{
    juce::PopupMenu menu;
    menu.addItem (100, "All channels", true, rack.midiChannel (slot) == RackProcessor::midiAllChannels);
    for (int ch = 1; ch <= 16; ++ch)
        menu.addItem (ch, "Channel " + juce::String (ch), true, rack.midiChannel (slot) == ch);
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (rows[(size_t) slot].midi), [this, slot] (int result)
    {
        if (result > 0)
            rack.setMidiChannel (slot, result == 100 ? RackProcessor::midiAllChannels : result);
    });
}

void RackEditor::openPanel (int slot)
{
    auto* p = rack.instrument (slot);
    if (p == nullptr)
        return;
    if (auto it = panels.find (p); it != panels.end())
    {
        it->second->toFront (true);
        return;
    }
    panels[p] = std::make_unique<PanelWindow> (*this, *p, slotName (slot) + ": " + p->getName());
}

juce::String RackEditor::describe (const RackCable& c) const
{
    const auto end = [this] (int slot, const juce::String& jack, bool output)
    {
        if (slot == rackJacks)
            return juce::String ("Rack ") + rack.rackJackLayout().input (rack.rackJackLayout().findInput (jack.toStdString())).label;
        auto* p = rack.instrument (slot);
        if (p == nullptr)
            return slotName (slot) + " " + jack;
        auto& bay = p->patchBay();
        const int index = output ? bay.findOutput (jack.toStdString()) : bay.findInput (jack.toStdString());
        const auto label = index < 0 ? jack : juce::String (output ? bay.output (index).label : bay.input (index).label);
        return slotName (slot) + " " + p->getName() + " " + label;
    };
    return end (c.fromSlot, c.fromJack, true) + "  ->  " + end (c.toSlot, c.toJack, false);
}

void RackEditor::addCable()
{
    // First the output, then the input: two menus, one per end.
    juce::PopupMenu from;
    for (int s = 0; s < numSlots; ++s)
        if (auto* p = rack.instrument (s))
        {
            juce::PopupMenu jacks;
            auto& bay = p->patchBay();
            for (int o = 0; o < bay.numOutputs(); ++o)
                if (! bay.output (o).hidden)
                    jacks.addItem (s * 1000 + o + 1, bay.output (o).label);
            from.addSubMenu (slotName (s) + ": " + p->getName(), jacks);
        }
    if (from.getNumItems() == 0)
        return;

    from.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (addCableButton), [this] (int picked)
    {
        if (picked <= 0)
            return;
        const int fromSlot = (picked - 1) / 1000, fromOutput = (picked - 1) % 1000;
        auto* source = rack.instrument (fromSlot);
        if (source == nullptr)
            return;
        const auto fromJack = juce::String (source->patchBay().output (fromOutput).id);

        juce::PopupMenu to;
        for (int s = 0; s < numSlots; ++s)
            if (auto* p = rack.instrument (s))
            {
                juce::PopupMenu jacks;
                auto& bay = p->patchBay();
                for (int i = 0; i < bay.numInputs(); ++i)
                    jacks.addItem (s * 1000 + i + 1, bay.input (i).label);
                to.addSubMenu (slotName (s) + ": " + p->getName(), jacks);
            }
        juce::PopupMenu outs;
        for (int i = 0; i < rack.rackJackLayout().numInputs(); ++i)
            outs.addItem (rackJacks * 1000 + i + 1, rack.rackJackLayout().input (i).label);
        to.addSubMenu ("Rack outputs", outs);

        to.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (addCableButton), [this, fromSlot, fromJack] (int dest)
        {
            if (dest <= 0)
                return;
            const int toSlot = (dest - 1) / 1000, toInput = (dest - 1) % 1000;
            juce::String toJack;
            if (toSlot == rackJacks)
                toJack = rack.rackJackLayout().input (toInput).id;
            else if (auto* p = rack.instrument (toSlot))
                toJack = p->patchBay().input (toInput).id;
            rack.addCable ({ fromSlot, fromJack, toSlot, toJack, juce::Colour (0xffd8352a) });
        });
    });
}

void RackEditor::removeCable()
{
    const auto& all = rack.getCables();
    if (all.empty())
        return;
    juce::PopupMenu menu;
    for (int i = 0; i < (int) all.size(); ++i)
        menu.addItem (i + 1, describe (all[(size_t) i]));
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (removeCableButton), [this] (int result)
    {
        const auto& now = rack.getCables();
        if (result > 0 && result <= (int) now.size())
        {
            const auto c = now[(size_t) result - 1];
            rack.removeCable (c.toSlot, c.toJack);
        }
    });
}
} // namespace omega::rack
