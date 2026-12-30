#include "Persistence/StepNoteState.h"

namespace omega
{
namespace
{
const juce::Identifier notesType { "stepNotes" }, lineType { "line" }, patternProperty { "pattern" }, lineProperty { "number" }, notesProperty { "notes" };
constexpr int digits = 8;
}

void writeStepNotes (juce::ValueTree& state, const StepNotes& notes)
{
    juce::ValueTree all (notesType);
    for (int p = 0; p < notes.numPatterns(); ++p)
        for (int l = 0; l < notes.numLines(); ++l)
        {
            if (! notes.hasNotes (p, l))
                continue;
            juce::String text;
            for (int s = 0; s < StepNotes::maxSteps; ++s)
                for (int i = 0; i < notes.notesPerStep(); ++i)
                {
                    const auto n = notes.note (p, l, s, i);
                    text << juce::String::toHexString ((int) (n.isThere() ? n.packed() : 0u)).paddedLeft ('0', digits);
                }
            juce::ValueTree one (lineType);
            one.setProperty (patternProperty, p + 1, nullptr);
            one.setProperty (lineProperty, l + 1, nullptr);
            one.setProperty (notesProperty, text, nullptr);
            all.appendChild (one, nullptr);
        }
    state.removeChild (state.getChildWithName (notesType), nullptr);
    state.appendChild (all, nullptr);
}

void readStepNotes (const juce::ValueTree& state, StepNotes& notes)
{
    const auto all = state.getChildWithName (notesType);
    for (int p = 0; p < notes.numPatterns(); ++p)
        for (int l = 0; l < notes.numLines(); ++l)
        {
            juce::String text;
            for (const auto& one : all)
                if ((int) one[patternProperty] == p + 1 && (int) one[lineProperty] == l + 1)
                    text = one[notesProperty].toString();
            for (int s = 0, at = 0; s < StepNotes::maxSteps; ++s)
                for (int i = 0; i < notes.notesPerStep(); ++i, at += digits)
                    notes.setNote (p, l, s, StepNote::from ((std::uint32_t) text.substring (at, at + digits).getHexValue32()), i);
        }
}
} // namespace omega
