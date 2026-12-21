#include "UI/PresetBar.h"
#include "UI/Theme.h"

namespace omega::ui
{
PresetBar::PresetBar (PresetManager& p, StatusBar& bar) : presets (p), status (bar)
{
    shownName = presets.currentName();
    startTimerHz (5);
}

void PresetBar::resized()
{
    auto r = getLocalBounds();
    areas[previous] = r.removeFromLeft (26);
    areas[save] = r.removeFromRight (58);
    r.removeFromRight (6);
    areas[next] = r.removeFromRight (26);
    areas[name] = r.reduced (3, 0);
}

void PresetBar::timerCallback()
{
    const auto current = presets.currentName();
    if (current != shownName)
    {
        shownName = current;
        repaint();
    }
}

void PresetBar::paint (juce::Graphics& g)
{
    // A recessed display for the name, small black buttons either side.
    const auto display = areas[name].toFloat();
    g.setColour (juce::Colours::black);
    g.fillRoundedRectangle (display, 3.0f);
    g.setColour (colour::knobRim);
    g.drawRoundedRectangle (display.reduced (0.5f), 3.0f, 1.0f);
    g.setColour (hover == name ? colour::text : colour::accent);
    g.setFont (panelFont (13.0f));
    g.drawFittedText (shownName, areas[name].reduced (8, 0), juce::Justification::centred, 1, 0.7f);
    g.setColour (colour::textDim);
    g.drawText ("v", areas[name].removeFromRight (16), juce::Justification::centred);

    const auto button = [&g, this] (Part part, const juce::String& text)
    {
        const auto r = areas[part].toFloat().reduced (1.0f, 2.0f);
        g.setColour (hover == part ? juce::Colour (0xff2c2d31) : juce::Colour (0xff17181a));
        g.fillRoundedRectangle (r, 3.0f);
        g.setColour (colour::knobRim);
        g.drawRoundedRectangle (r, 3.0f, 1.0f);
        g.setColour (colour::text);
        g.setFont (panelFont (11.5f));
        g.drawText (text, areas[part], juce::Justification::centred);
    };
    button (previous, "<");
    button (next, ">");
    button (save, "SAVE");
}

int PresetBar::partAt (juce::Point<int> p) const
{
    for (int i = 0; i < numParts; ++i)
        if (areas[(size_t) i].contains (p))
            return i;
    return -1;
}

void PresetBar::mouseMove (const juce::MouseEvent& e)
{
    const int part = partAt (e.getPosition());
    if (part != hover)
    {
        hover = part;
        repaint();
    }
    static const char* hints[] = { "Previous preset", "Preset: click for the list, Init, save as, delete",
                                   "Next preset", "Save this preset (asks for a name)" };
    status.show (part < 0 ? juce::String() : juce::String (hints[part]) + "   (" + presets.folder().getFullPathName() + ")");
}

void PresetBar::mouseDown (const juce::MouseEvent& e)
{
    switch (partAt (e.getPosition()))
    {
        case previous: presets.step (-1); break;
        case next:     presets.step (1); break;
        case name:     showMenu(); break;
        case save:
        {
            const auto current = presets.currentName();
            const bool readOnly = current == PresetManager::initName || presets.isFactory (current);
            askNameAndSave (readOnly ? juce::String() : current);
            break;
        }
        default:       break;
    }
    timerCallback();
}

void PresetBar::showMenu()
{
    juce::PopupMenu menu;
    const auto files = presets.presets();
    const auto current = presets.currentName();

    menu.addItem (1, PresetManager::initName, true, current == PresetManager::initName);
    const auto factory = presets.factoryNames();
    if (! factory.isEmpty())
    {
        menu.addSectionHeader ("Factory");
        for (int i = 0; i < factory.size(); ++i)
            menu.addItem (1000 + i, factory[i], true, factory[i] == current);
    }
    menu.addSectionHeader ("Saved");
    if (files.isEmpty())
        menu.addItem (-1, "(no saved presets yet)", false);
    for (int i = 0; i < files.size(); ++i)
        menu.addItem (100 + i, files[i].getFileNameWithoutExtension(), true, files[i].getFileNameWithoutExtension() == current);
    menu.addSeparator();
    menu.addItem (2, "Save as new...");
    menu.addItem (3, "Delete \"" + current + "\"", presets.fileFor (current).existsAsFile());
    menu.addItem (4, "Show preset folder");

    // Placed by screen area, not attached to this component: attached, the menu takes its scale from
    // the panel's zoom transform, and in a host (Bitwig) it shrank and vanished as it opened. The
    // patch bay's menus, which are not attached, never did.
    const auto area = getScreenBounds();
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetScreenArea (area).withMinimumWidth (area.getWidth()),
                        [this, files] (int result)
    {
        if (result == 1)
            presets.loadInit();
        else if (result == 2)
            askNameAndSave ({});
        else if (result == 3)
            confirmDelete();
        else if (result == 4)
        {
            presets.folder().createDirectory();
            presets.folder().startAsProcess();
        }
        else if (result >= 1000)
            presets.loadFactory (result - 1000);
        else if (result >= 100 && result - 100 < files.size())
            presets.load (files[result - 100]);
        timerCallback();
    });
}

// The dialogs belong to the plugin window, not this bar, for the same reason as the menu: they
// take their scale from the component they belong to, and this one sits inside the zoom transform.
void PresetBar::askNameAndSave (const juce::String& suggestion)
{
    auto* window = new juce::AlertWindow ("Save preset", "Name for this preset:", juce::MessageBoxIconType::NoIcon, getTopLevelComponent());
    window->addTextEditor ("name", suggestion);
    window->addButton ("Save", 1, juce::KeyPress (juce::KeyPress::returnKey));
    window->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    juce::Component::SafePointer<PresetBar> self (this);
    window->enterModalState (true, juce::ModalCallbackFunction::create ([self, window] (int result)
    {
        if (result == 1 && self != nullptr)
            self->saveChecked (window->getTextEditorContents ("name"));
    }), true);
}

void PresetBar::saveChecked (const juce::String& name)
{
    if (name.trim().isEmpty())
        return;
    if (presets.isFactory (name.trim()) || name.trim() == PresetManager::initName)
    {
        status.show ("\"" + name.trim() + "\" is a built-in preset; save under another name");
        return;
    }

    const auto save = [this, name]
    {
        if (! presets.save (name))
            status.show ("Could not save the preset to " + presets.folder().getFullPathName());
        timerCallback();
    };

    // Saving over the preset that is loaded is the usual case; any other existing name asks first.
    if (presets.fileFor (name).existsAsFile() && name.trim() != presets.currentName())
    {
        juce::Component::SafePointer<PresetBar> self (this);
        juce::AlertWindow::showAsync (juce::MessageBoxOptions()
                                          .withTitle ("Replace preset?")
                                          .withMessage ("A preset called \"" + name.trim() + "\" already exists. Replace it?")
                                          .withButton ("Replace", 1).withButton ("Cancel", 0)
                                          .withAssociatedComponent (getTopLevelComponent()),
                                      [self, save] (int result) { if (result == 1 && self != nullptr) save(); });
        return;
    }
    save();
}

void PresetBar::confirmDelete()
{
    const auto file = presets.fileFor (presets.currentName());
    juce::Component::SafePointer<PresetBar> self (this);
    juce::AlertWindow::showAsync (juce::MessageBoxOptions()
                                      .withTitle ("Delete preset?")
                                      .withMessage ("Delete \"" + presets.currentName() + "\"? This cannot be undone.")
                                      .withButton ("Delete", 1).withButton ("Cancel", 0)
                                      .withAssociatedComponent (getTopLevelComponent()),
                                  [self, file] (int result)
                                  {
                                      if (result == 1 && self != nullptr)
                                      {
                                          self->presets.remove (file);
                                          self->presets.loadInit();
                                          self->timerCallback();
                                      }
                                  });
}
} // namespace omega::ui
