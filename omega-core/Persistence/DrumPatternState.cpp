#include "Persistence/DrumPatternState.h"

#include <algorithm>
#include <array>
#include <vector>

namespace omega
{
namespace
{
const juce::Identifier patternsType { "patterns" }, patternType { "pattern" }, numberProperty { "number" }, lengthProperty { "length" },
    scaleProperty { "stepsPerQuarter" }, hitsProperty { "hits" }, accentsProperty { "accents" }, skippedProperty { "skipped" },
    lengthsProperty { "voiceLengths" }, levelsProperty { "levels" }, songsType { "songs" }, songType { "song" }, barsProperty { "bars" }, signProperty { "sign" };
// Rows only some machines have.
const struct { juce::Identifier property; std::array<std::uint64_t, DrumPattern::maxVoices> DrumPattern::* row; } extraRows[] = {
    { "soft", &DrumPattern::soft }, { "chance", &DrumPattern::maybe }, { "flam", &DrumPattern::flam }, { "twice", &DrumPattern::twice }, { "often", &DrumPattern::often }, { "leftOut", &DrumPattern::leftOut } };

using Rows = std::array<std::uint64_t, DrumPattern::maxVoices>;

juce::String textOf (const Rows& rows, int numVoices)
{
    juce::StringArray text;
    for (int v = 0; v < numVoices; ++v)
        text.add (juce::String::toHexString ((juce::int64) rows[(size_t) v]));
    return text.joinIntoString (" ");
}

void readRows (const juce::var& value, Rows& rows, int numVoices)
{
    const auto text = juce::StringArray::fromTokens (value.toString(), " ", {});
    for (int v = 0; v < std::min (numVoices, text.size()); ++v)
        rows[(size_t) v] = (std::uint64_t) text[v].getHexValue64();
}
} // namespace

void writeDrumPatterns (juce::ValueTree& state, const DrumSequencer& sequencer, int numVoices)
{
    state.removeChild (state.getChildWithName (patternsType), nullptr);
    juce::ValueTree all (patternsType);
    for (int i = 0; i < DrumSequencer::numPatterns; ++i)
    {
        const auto p = sequencer.pattern (i);
        if (p == DrumPattern())
            continue;
        juce::ValueTree one (patternType);
        one.setProperty (numberProperty, i + 1, nullptr);
        one.setProperty (lengthProperty, p.length, nullptr);
        one.setProperty (scaleProperty, p.stepsPerQuarter, nullptr);
        one.setProperty (hitsProperty, textOf (p.hits, numVoices), nullptr);
        for (const auto& extra : extraRows)
            if (p.*extra.row != Rows {})
                one.setProperty (extra.property, textOf (p.*extra.row, numVoices), nullptr);
        if (p.lengths != std::array<int, DrumPattern::maxVoices> {})
        {
            juce::StringArray text;
            for (int v = 0; v < numVoices; ++v)
                text.add (juce::String (p.lengths[(size_t) v]));
            one.setProperty (lengthsProperty, text.joinIntoString (" "), nullptr);
        }
        if (p.levels != decltype (p.levels) {})
        {
            juce::StringArray text;
            for (const auto l : p.levels)
                text.add (juce::String ((int) l));
            one.setProperty (levelsProperty, text.joinIntoString (" "), nullptr);
        }
        if (p.accents != 0)
            one.setProperty (accentsProperty, juce::String::toHexString ((juce::int64) p.accents), nullptr);
        if (p.skipped != 0)
            one.setProperty (skippedProperty, juce::String::toHexString ((juce::int64) p.skipped), nullptr);
        all.appendChild (one, nullptr);
    }
    state.appendChild (all, nullptr);
}

void readDrumPatterns (const juce::ValueTree& state, DrumSequencer& sequencer, int numVoices)
{
    const auto all = state.getChildWithName (patternsType);
    if (! all.isValid())
        return;
    std::vector<DrumPattern> loaded ((size_t) DrumSequencer::numPatterns);
    for (const auto& one : all)
    {
        const int index = (int) one[numberProperty] - 1;
        if (index < 0 || index >= DrumSequencer::numPatterns)
            continue;
        auto& p = loaded[(size_t) index];
        p.length = one[lengthProperty];
        p.stepsPerQuarter = one[scaleProperty];
        readRows (one[hitsProperty], p.hits, numVoices);
        for (const auto& extra : extraRows)
            readRows (one[extra.property], p.*extra.row, numVoices);
        const auto lengths = juce::StringArray::fromTokens (one[lengthsProperty].toString(), " ", {});
        for (int v = 0; v < std::min (numVoices, lengths.size()); ++v)
            p.lengths[(size_t) v] = lengths[v].getIntValue();
        const auto levels = juce::StringArray::fromTokens (one[levelsProperty].toString(), " ", {});
        for (int i = 0; i < std::min (DrumPattern::maxSteps, levels.size()); ++i)
            p.levels[(size_t) i] = (std::uint8_t) juce::jlimit (0, 255, levels[i].getIntValue());
        p.accents = (std::uint64_t) one[accentsProperty].toString().getHexValue64();
        p.skipped = (std::uint64_t) one[skippedProperty].toString().getHexValue64();
    }
    for (int i = 0; i < DrumSequencer::numPatterns; ++i)
        sequencer.setPattern (i, loaded[(size_t) i]);
}

void writeDrumSongs (juce::ValueTree& state, const DrumSongs& songs)
{
    state.removeChild (state.getChildWithName (songsType), nullptr);
    juce::ValueTree all (songsType);
    for (int s = 0; s < DrumSongs::maxSongs; ++s)
    {
        if (songs.length (s) == 0)
            continue;
        juce::StringArray bars;
        for (int i = 0; i < songs.length (s); ++i)
            bars.add (juce::String (songs.pattern (s, i) + 1));
        juce::ValueTree one (songType);
        one.setProperty (numberProperty, s + 1, nullptr);
        one.setProperty (barsProperty, bars.joinIntoString (" "), nullptr);
        if (songs.sign (s) >= 0)
            one.setProperty (signProperty, songs.sign (s) + 1, nullptr);
        all.appendChild (one, nullptr);
    }
    state.appendChild (all, nullptr);
}

void readDrumSongs (const juce::ValueTree& state, DrumSongs& songs)
{
    const auto all = state.getChildWithName (songsType);
    if (! all.isValid())
        return;
    for (int s = 0; s < DrumSongs::maxSongs; ++s)
    {
        const auto one = all.getChildWithProperty (numberProperty, s + 1);
        const auto bars = juce::StringArray::fromTokens (one[barsProperty].toString(), " ", {});
        const int count = one.isValid() ? std::min (bars.size(), DrumSongs::maxBars) : 0;
        songs.setLength (s, count);
        for (int i = 0; i < count; ++i)
            songs.setBar (s, i, bars[i].getIntValue() - 1);
        songs.setSign (s, (int) one[signProperty] - 1);
    }
}
} // namespace omega
