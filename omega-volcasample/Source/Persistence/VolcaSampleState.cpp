#include "Persistence/VolcaSampleState.h"

namespace omega::volcasample
{
namespace
{
const juce::Identifier soundsType { "sounds" }, partType { "part" }, songType { "song" }, sequenceProperty { "sequence" }, numberProperty { "number" },
    sampleProperty { "sample" }, knobsProperty { "knobs" }, switchesProperty { "switches" }, orderProperty { "order" };

// A row of a motion is named after its knob; the ends of the three that move within a step have "End" added.
juce::Identifier laneId (int lane) { return "move" + juce::String (partKnobs[knobOfLane (lane)].id) + (lane < numPartKnobs ? "" : "End"); }
} // namespace

void writeSounds (juce::ValueTree& state, const VolcaSampleMemory& memory, int onPanel)
{
    juce::ValueTree all (soundsType);
    for (int s = 0; s < numSequences; ++s)
        for (int p = 0; p < numParts; ++p)
        {
            auto sound = memory.sound (s, p);
            if (s == onPanel)
            {
                const auto moves = sound.moves;
                sound = PartSound::initial (p);
                sound.moves = moves;
            }
            if (sound == PartSound::initial (p))
                continue;
            juce::ValueTree one (partType);
            one.setProperty (sequenceProperty, s + 1, nullptr);
            one.setProperty (numberProperty, p + 1, nullptr);
            one.setProperty (sampleProperty, sound.sample, nullptr);
            juce::StringArray knobs;
            for (const float k : sound.knobs)
                knobs.add (juce::String (k, 6));
            one.setProperty (knobsProperty, knobs.joinIntoString (" "), nullptr);
            int switches = 0;
            for (int w = 0; w < numPartSwitches; ++w)
                switches |= sound.switches[(size_t) w] ? 1 << w : 0;
            one.setProperty (switchesProperty, switches, nullptr);
            for (int l = 0; l < numLanes; ++l)
                if (const auto& row = sound.moves[(size_t) l]; row != std::array<std::uint8_t, stepCount> {})
                    one.setProperty (laneId (l), juce::String::toHexString (row.data(), (int) row.size(), 0), nullptr);
            all.appendChild (one, nullptr);
        }
    for (int s = 0; s < numSongs; ++s)
        if (const auto song = memory.song (s); song != VolcaSampleMemory::noSong())
        {
            juce::StringArray order;
            for (const int sequence : song)
                order.add (juce::String (sequence + 1));
            all.appendChild ({ songType, { { numberProperty, s + 1 }, { orderProperty, order.joinIntoString (" ") } } }, nullptr);
        }
    state.removeChild (state.getChildWithName (soundsType), nullptr); // a state once loaded still has those
    state.appendChild (all, nullptr);
}

void readSounds (const juce::ValueTree& state, VolcaSampleMemory& memory)
{
    // Worked out first and then written, so that nothing playing hears it half cleared.
    std::vector<PartSound> sounds;
    for (int s = 0; s < numSequences; ++s)
        for (int p = 0; p < numParts; ++p)
            sounds.push_back (PartSound::initial (p));
    std::array<VolcaSampleMemory::Song, numSongs> songs;
    songs.fill (VolcaSampleMemory::noSong());

    for (const auto& one : state.getChildWithName (soundsType))
    {
        const int number = (int) one[numberProperty] - 1;
        if (one.hasType (songType) && juce::isPositiveAndBelow (number, numSongs))
        {
            const auto order = juce::StringArray::fromTokens (one[orderProperty].toString(), " ", {});
            for (int i = 0; i < std::min (numSongPlaces, order.size()); ++i)
                songs[(size_t) number][(size_t) i] = (std::int8_t) juce::jlimit (-1, numSequences - 1, order[i].getIntValue() - 1);
        }
        const int sequence = (int) one[sequenceProperty] - 1;
        if (! one.hasType (partType) || ! juce::isPositiveAndBelow (number, numParts) || ! juce::isPositiveAndBelow (sequence, numSequences))
            continue;
        auto& sound = sounds[(size_t) (sequence * numParts + number)];
        sound.sample = one[sampleProperty];
        const auto knobs = juce::StringArray::fromTokens (one[knobsProperty].toString(), " ", {});
        for (int k = 0; k < std::min ((int) numPartKnobs, knobs.size()); ++k)
            sound.knobs[(size_t) k] = knobs[k].getFloatValue();
        for (int w = 0; w < numPartSwitches; ++w)
            sound.switches[(size_t) w] = ((int) one[switchesProperty] >> w & 1) != 0;
        for (int l = 0; l < numLanes; ++l)
        {
            juce::MemoryBlock row;
            row.loadFromHexString (one[laneId (l)].toString());
            if (row.getSize() <= stepCount) // the first version had sixteen
                std::copy_n (static_cast<const std::uint8_t*> (row.getData()), row.getSize(), sound.moves[(size_t) l].begin());
        }
    }
    for (int s = 0; s < numSequences; ++s)
        for (int p = 0; p < numParts; ++p)
            memory.setSound (s, p, sounds[(size_t) (s * numParts + p)]);
    for (int s = 0; s < numSongs; ++s)
        memory.setSong (s, songs[(size_t) s]);
}
} // namespace omega::volcasample
