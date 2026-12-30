#include "Persistence/MotionState.h"

namespace omega
{
namespace
{
const juce::Identifier motionType { "motion" }, rowsType { "moves" }, patternProperty { "pattern" }, voiceProperty { "voice" }, onProperty { "on" };
}

juce::String motionText (const MotionRow& row) { return juce::String::toHexString (row.data(), (int) row.size(), 0); }

MotionRow motionFrom (const juce::String& text)
{
    MotionRow row {};
    juce::MemoryBlock data;
    data.loadFromHexString (text);
    if (data.getSize() <= row.size())
        std::copy_n (static_cast<const std::uint8_t*> (data.getData()), data.getSize(), row.begin());
    return row;
}

void writeMotion (juce::ValueTree& state, const MotionMemory& memory, const juce::StringArray& laneNames)
{
    jassert (laneNames.size() == memory.numLanes());
    juce::ValueTree all (motionType);
    for (int p = 0; p < memory.numPatterns(); ++p)
        for (int v = 0; v < memory.numVoices(); ++v)
            if (memory.hasMoves (p, v) || ! memory.isOn (p, v))
            {
                juce::ValueTree one (rowsType);
                one.setProperty (patternProperty, p + 1, nullptr);
                one.setProperty (voiceProperty, v + 1, nullptr);
                one.setProperty (onProperty, memory.isOn (p, v), nullptr);
                for (int l = 0; l < memory.numLanes(); ++l)
                    if (memory.hasMoves (p, v, l))
                        one.setProperty (laneNames[l], motionText (memory.row (p, v, l)), nullptr);
                all.appendChild (one, nullptr);
            }
    state.removeChild (state.getChildWithName (motionType), nullptr);
    state.appendChild (all, nullptr);
}

void readMotion (const juce::ValueTree& state, MotionMemory& memory, const juce::StringArray& laneNames)
{
    // Every row is written, those without any as such, so nothing playing hears it half cleared for long.
    const auto all = state.getChildWithName (motionType);
    for (int p = 0; p < memory.numPatterns(); ++p)
        for (int v = 0; v < memory.numVoices(); ++v)
        {
            juce::ValueTree mine;
            for (const auto& one : all)
                if ((int) one[patternProperty] == p + 1 && (int) one[voiceProperty] == v + 1)
                    mine = one;
            memory.setOn (p, v, (bool) mine.getProperty (onProperty, true));
            for (int l = 0; l < memory.numLanes(); ++l)
                memory.setRow (p, v, l, mine.isValid() ? motionFrom (mine[laneNames[l]].toString()) : MotionRow {});
        }
}
} // namespace omega
