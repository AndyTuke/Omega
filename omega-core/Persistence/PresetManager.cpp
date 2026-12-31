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
    const auto& product = processor.getProductInfo();
    return folderFor (juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
                          .getChildFile ("Omega").getChildFile ("Presets"),
                      product.name, product.formerName);
}

juce::File PresetManager::folderFor (const juce::File& root, const juce::String& name, const juce::String& formerName)
{
    const auto current = root.getChildFile (name);
    if (formerName.isEmpty() || formerName == name || current.exists())
        return current;
    // First run under a new name. Copied, not moved: an older copy of the plugin still finds its own.
    const auto former = root.getChildFile (formerName);
    if (former.isDirectory())
        former.copyDirectoryTo (current);
    return current;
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
    const juce::ScopedLock lock (processor.stateTreeLock());
    const auto name = processor.getState().state.getProperty (presetNameProperty).toString();
    return name.isEmpty() ? juce::String (initName) : name;
}

void PresetManager::setCurrentName (const juce::String& name)
{
    const juce::ScopedLock lock (processor.stateTreeLock());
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
    if (xml == nullptr || ! processor.restorePreset (*xml))
        return false;
    setCurrentName (file.getFileNameWithoutExtension());
    return true;
}

void PresetManager::loadInit()
{
    processor.restoreDefaultState();
    setCurrentName (initName);
}

juce::StringArray PresetManager::factoryNames() const
{
    return processor.getFactoryPresetNames();
}

void PresetManager::loadFactory (int index)
{
    const auto names = factoryNames();
    if (! juce::isPositiveAndBelow (index, names.size()))
        return;
    const ProcessorBase::ScopedLoad load (processor); // Init and the preset over it land together
    processor.restoreDefaultSound();
    processor.applyFactoryPreset (index);
    setCurrentName (names[index]);
}

bool PresetManager::remove (const juce::File& file)
{
    if (! file.existsAsFile() || ! file.deleteFile())
        return false;
    if (file == fileFor (currentName()))
        setCurrentName (initName); // the name only: the sound and the patterns in use may be kept nowhere else
    return true;
}

void PresetManager::step (int direction)
{
    // One list: the factory presets first, then the saved ones.
    const auto factory = factoryNames();
    const auto files = presets();
    const int total = factory.size() + files.size();
    if (total == 0)
        return;

    const auto nameAt = [&] (int i) { return i < factory.size() ? factory[i] : files[i - factory.size()].getFileNameWithoutExtension(); };
    int index = -1;
    for (int i = 0; i < total && index < 0; ++i)
        if (nameAt (i) == currentName())
            index = i;

    const int next = index < 0 ? (direction > 0 ? 0 : total - 1)
                               : (index + direction + total) % total;
    if (next < factory.size())
        loadFactory (next);
    else
        load (files[next - factory.size()]);
}
} // namespace omega
