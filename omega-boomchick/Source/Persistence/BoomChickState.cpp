#include "Persistence/BoomChickState.h"

namespace omega::boomchick
{
namespace
{
const juce::Identifier memoryType { "memory" }, songType { "song" }, numberProperty { "number" }, partsProperty { "parts" }, loopsProperty { "loops" }, rolledProperty { "rolledTracks" },
    rollsProperty { "rolls" }, doubtedProperty { "doubtedTracks" }, chanceProperty { "chance" }, channelsProperty { "channels" };
}

void writeMemory (juce::ValueTree& state, const BoomChickMemory& m)
{
    state.removeChild (state.getChildWithName (memoryType), nullptr);
    juce::ValueTree all (memoryType);
    all.setProperty (rolledProperty, (int) m.rolledTracks.load(), nullptr);
    all.setProperty (rollsProperty, m.rolls.load(), nullptr);
    all.setProperty (doubtedProperty, (int) m.doubtedTracks.load(), nullptr);
    all.setProperty (chanceProperty, m.chance.load(), nullptr);
    juce::StringArray channels;
    for (const auto& c : m.channels)
        channels.add (juce::String (c.load()));
    all.setProperty (channelsProperty, channels.joinIntoString (" "), nullptr);
    for (int s = 0; s < numSongs; ++s)
    {
        const int n = m.songParts (s);
        if (n == 0 && m.loops (s))
            continue;
        juce::StringArray parts;
        for (int i = 0; i < n; ++i)
            parts.add (juce::String (m.part (s, i) + 1));
        juce::ValueTree one (songType);
        one.setProperty (numberProperty, s + 1, nullptr);
        one.setProperty (partsProperty, parts.joinIntoString (" "), nullptr);
        one.setProperty (loopsProperty, m.loops (s) ? 1 : 0, nullptr);
        all.appendChild (one, nullptr);
    }
    state.appendChild (all, nullptr);
}

void readMemory (const juce::ValueTree& state, BoomChickMemory& m)
{
    m.clear();
    const auto all = state.getChildWithName (memoryType);
    if (! all.isValid())
        return;
    const auto number = [&all] (const juce::Identifier& id, int fallback) { return (int) all.getProperty (id, fallback); };
    m.rolledTracks = (std::uint32_t) number (rolledProperty, (int) BoomChickMemory::hats) & BoomChickMemory::allTracks;
    m.doubtedTracks = (std::uint32_t) number (doubtedProperty, (int) BoomChickMemory::allTracks) & BoomChickMemory::allTracks;
    m.rolls = juce::jlimit (1, 8, number (rollsProperty, 2));
    m.chance = juce::jlimit (0, 55, number (chanceProperty, 10));
    const auto channels = juce::StringArray::fromTokens (all[channelsProperty].toString(), " ", {});
    for (int t = 0; t < std::min ((int) numTracks, channels.size()); ++t)
        m.channels[t] = juce::jlimit (1, 16, channels[t].getIntValue());
    for (const auto& one : all)
    {
        const int s = (int) one[numberProperty] - 1;
        if (! juce::isPositiveAndBelow (s, numSongs))
            continue;
        int place = 0;
        for (const auto& part : juce::StringArray::fromTokens (one[partsProperty].toString(), " ", {}))
            if (const int save = part.getIntValue() - 1; juce::isPositiveAndBelow (save, numSaves) && place < songLength)
                m.setPart (s, place++, save);
        m.setLoops (s, (int) one[loopsProperty] != 0);
    }
}
} // namespace omega::boomchick
