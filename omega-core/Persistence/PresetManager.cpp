#include "Persistence/PresetManager.h"
#include "Plugin/ProcessorBase.h"

namespace omega
{
namespace
{
const juce::Identifier presetNameProperty { "presetName" };
} // namespace

PresetManager::PresetManager (ProcessorBase& p) : processor (p) {}

juce::File PresetManager::folder() const
{
    if (folderOverride != juce::File())
        return folderOverride;
    return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
        .getChildFile ("Omega").getChildFile ("Presets").getChildFile (JucePlugin_Name);
}

juce::File PresetManager::fileFor (const juce::String& name) const
{
    return folder().getChildFile (juce::File::createLegalFileName (name.trim()) + extension);
}

juce::Array<juce::File> PresetManager::presets() const
{
    auto files = folder().findChildFiles (juce::File::findFiles, false, juce::String ("*") + extension);
    std::sort (files.begin(), files.end(), [] (const juce::File& a, const juce::File& b)
    {
        return a.getFileNameWithoutExtension().compareNatural (b.getFileNameWithoutExtension()) < 0;
    });
    return files;
}

juce::String PresetManager::currentName() const
{
    const auto name = processor.getState().state.getProperty (presetNameProperty).toString();
    return name.isEmpty() ? juce::String (initName) : name;
}

void PresetManager::setCurrentName (const juce::String& name)
{
    processor.getState().state.setProperty (presetNameProperty, name, nullptr);
}

bool PresetManager::save (const juce::String& name)
{
    const auto clean = name.trim();
    if (clean.isEmpty())
        return false;
    if (! folder().createDirectory())
        return false;

    setCurrentName (clean);
    auto xml = processor.stateAsXml();
    return xml != nullptr && xml->writeTo (fileFor (clean));
}

bool PresetManager::load (const juce::File& file)
{
    auto xml = juce::parseXML (file);
    if (xml == nullptr || ! processor.restoreStateFromXml (*xml))
        return false;
    setCurrentName (file.getFileNameWithoutExtension());
    return true;
}

void PresetManager::loadInit()
{
    processor.restoreDefaultState();
    setCurrentName (initName);
}

bool PresetManager::remove (const juce::File& file)
{
    return file.existsAsFile() && file.deleteFile();
}

void PresetManager::step (int direction)
{
    const auto all = presets();
    if (all.isEmpty())
        return;

    int index = -1;
    for (int i = 0; i < all.size(); ++i)
        if (all[i].getFileNameWithoutExtension() == currentName())
            index = i;

    const int next = index < 0 ? (direction > 0 ? 0 : all.size() - 1)
                               : (index + direction + all.size()) % all.size();
    load (all[next]);
}
} // namespace omega
