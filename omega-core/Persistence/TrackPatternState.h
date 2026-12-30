#pragma once

#include <Sequencer/TrackSequencer.h>

#include <juce_data_structures/juce_data_structures.h>

#include <memory>

namespace omega
{
// A TrackSequencer's patterns in an instrument's saved state: the one being played as number 0, then every saved one that is
// not as new. A track is its settings, then the steps that are not empty, each as its place and its packed word.
namespace trackPatterns
{
inline const juce::Identifier all { "trackPatterns" }, one { "pattern" }, number { "number" }, track { "track" }, settings { "settings" }, steps { "steps" };
}

template <int NumTracks, int NumSaved>
void writeTrackPatterns (juce::ValueTree& state, const TrackSequencer<NumTracks, NumSaved>& from)
{
    using Tracks = TrackSequencer<NumTracks, NumSaved>;
    state.removeChild (state.getChildWithName (trackPatterns::all), nullptr);
    juce::ValueTree all (trackPatterns::all);
    const auto empty = std::make_unique<typename Tracks::Pattern>();
    for (int n = 0; n <= NumSaved; ++n)
    {
        const auto p = std::make_unique<typename Tracks::Pattern> (from.get (n == 0 ? Tracks::working : n - 1));
        if (n > 0 && *p == *empty)
            continue;
        juce::ValueTree one (trackPatterns::one);
        one.setProperty (trackPatterns::number, n, nullptr);
        for (int t = 0; t < NumTracks; ++t)
        {
            juce::StringArray settings, steps;
            for (const int v : p->settings[(size_t) t])
                settings.add (juce::String (v));
            for (int i = 0; i < Tracks::maxSteps; ++i)
                if (const auto word = p->steps[(size_t) t][(size_t) i].packed(); word != 0)
                    steps.add (juce::String (i) + ":" + juce::String (word));
            juce::ValueTree track (trackPatterns::track);
            track.setProperty (trackPatterns::settings, settings.joinIntoString (" "), nullptr);
            track.setProperty (trackPatterns::steps, steps.joinIntoString (" "), nullptr);
            one.appendChild (track, nullptr);
        }
        all.appendChild (one, nullptr);
    }
    state.appendChild (all, nullptr);
}

// One not in the state becomes empty; a state with none at all changes nothing.
template <int NumTracks, int NumSaved>
void readTrackPatterns (const juce::ValueTree& state, TrackSequencer<NumTracks, NumSaved>& to)
{
    using Tracks = TrackSequencer<NumTracks, NumSaved>;
    const auto all = state.getChildWithName (trackPatterns::all);
    if (! all.isValid())
        return;
    for (int n = 0; n <= NumSaved; ++n)
    {
        const auto one = all.getChildWithProperty (trackPatterns::number, n);
        const auto p = std::make_unique<typename Tracks::Pattern>();
        for (int t = 0; t < std::min (NumTracks, one.getNumChildren()); ++t)
        {
            const auto settings = juce::StringArray::fromTokens (one.getChild (t)[trackPatterns::settings].toString(), " ", {});
            for (int i = 0; i < std::min ((int) numTrackSettings, settings.size()); ++i)
                p->settings[(size_t) t][(size_t) i] = settings[i].getIntValue(); // the sequencer holds them in range
            for (const auto& s : juce::StringArray::fromTokens (one.getChild (t)[trackPatterns::steps].toString(), " ", {}))
                if (const int i = s.getIntValue(); s.containsChar (':') && juce::isPositiveAndBelow (i, Tracks::maxSteps))
                    p->steps[(size_t) t][(size_t) i] = TrackStep::unpacked ((std::uint32_t) s.fromFirstOccurrenceOf (":", false, false).getLargeIntValue());
        }
        to.set (n == 0 ? Tracks::working : n - 1, *p);
    }
}
} // namespace omega
