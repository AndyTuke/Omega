#pragma once

#include <juce_core/juce_core.h>

#include <type_traits>
#include <utility>

namespace omega
{
// Groups of small numbers (Sequencer/Cell.h), each saved as one line of text. A product says what is in a group with a
// function eachOf (group, kind..., f) beside its type, which calls f (cell, lowest, highest) for each in an order that stays.
template <typename Group, typename... Kind> juce::String textOf (const Group& group, Kind... kind)
{
    juce::StringArray all;
    eachOf (const_cast<Group&> (group), kind..., [&all] (auto& cell, int, int) { all.add (juce::String ((int) cell.get())); });
    return all.joinIntoString (" ");
}
// What is missing stays as it is; what is out of range goes to the nearest that is in it.
template <typename Group, typename... Kind> void readInto (Group& group, const juce::String& text, Kind... kind)
{
    const auto words = juce::StringArray::fromTokens (text, " ", "");
    int at = 0;
    eachOf (group, kind..., [&] (auto& cell, int low, int high)
    {
        if (at < words.size() && words[at].isNotEmpty())
            cell = (std::remove_cvref_t<decltype (cell.get())>) juce::jlimit (low, high, words[at].getIntValue());
        ++at;
    });
}
} // namespace omega
