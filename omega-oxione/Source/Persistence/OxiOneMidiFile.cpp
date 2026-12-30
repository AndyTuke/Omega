#include "Persistence/OxiOneMidiFile.h"

#include <algorithm>

namespace omega::oxione
{
namespace
{
constexpr int beatsKept = Clip::mostBars * Clip::beatsPerBar, ticksKept = beatsKept * Clip::ticksPerBeat;

// In order, no more than the original holds and plays at once, and as many bars as that takes.
std::shared_ptr<const Clip> finished (std::vector<Clip::Note> notes, const juce::String& name)
{
    std::stable_sort (notes.begin(), notes.end(), [] (const auto& a, const auto& b) { return a.at < b.at; });
    auto clip = std::make_shared<Clip>();
    int last = 1;
    for (const auto& n : notes)
    {
        const auto sounding = std::count_if (clip->notes.begin(), clip->notes.end(), [&n] (const auto& o) { return o.at + o.length > n.at; });
        if (sounding >= Clip::mostAtOnce || (int) clip->notes.size() >= Clip::mostNotes)
            continue;
        clip->notes.push_back (n);
        last = std::max (last, std::min (ticksKept, n.at + n.length));
    }
    if (clip->notes.empty())
        return nullptr;
    constexpr int bar = Clip::beatsPerBar * Clip::ticksPerBeat;
    clip->bars = std::clamp ((last + bar - 1) / bar, 1, Clip::mostBars);
    clip->name = name.substring (0, 60).toStdString();
    return clip;
}
} // namespace

std::shared_ptr<const Clip> readMidiFile (const juce::File& source)
{
    juce::FileInputStream in (source);
    juce::MidiFile file;
    if (in.failedToOpen() || in.getTotalLength() > 8 * 1024 * 1024 || ! file.readFrom (in))
        return nullptr;
    // Its own ticks to beats; a file that counts film frames is taken at 120.
    double perBeat = file.getTimeFormat();
    if (perBeat <= 0.0)
    {
        file.convertTimestampTicksToSeconds();
        perBeat = 0.5;
    }
    std::vector<Clip::Note> notes;
    for (int t = 0; t < file.getNumTracks(); ++t)
        for (const auto* e : *file.getTrack (t))
        {
            const auto& m = e->message;
            const double from = m.getTimeStamp() / perBeat;
            if (! m.isNoteOn() || ! (from >= 0.0 && from < beatsKept))
                continue;
            const double to = e->noteOffObject != nullptr ? e->noteOffObject->message.getTimeStamp() / perBeat : from + 0.25;
            const int at = juce::roundToInt (from * Clip::ticksPerBeat);
            if (at < ticksKept)
                notes.push_back ({ (std::uint16_t) at, (std::uint16_t) juce::jlimit (1, ticksKept, juce::roundToInt (juce::jlimit (0.0, (double) beatsKept, to - from) * Clip::ticksPerBeat)),
                                   (std::uint8_t) m.getNoteNumber(), (std::uint8_t) juce::jmax (1, (int) m.getVelocity()) });
        }
    return finished (std::move (notes), source.getFileNameWithoutExtension());
}

juce::String clipText (const Clip& clip)
{
    juce::String text;
    text << clip.bars;
    for (const auto& n : clip.notes)
        text << ' ' << (int) n.at << ' ' << (int) n.length << ' ' << (int) n.note << ' ' << (int) n.velocity;
    return text;
}

std::shared_ptr<const Clip> clipFrom (const juce::String& name, const juce::String& text)
{
    const auto words = juce::StringArray::fromTokens (text, " ", "");
    std::vector<Clip::Note> notes;
    for (int i = 1; i + 3 < words.size() && (int) notes.size() < Clip::mostNotes; i += 4)
        notes.push_back ({ (std::uint16_t) juce::jlimit (0, ticksKept - 1, words[i].getIntValue()), (std::uint16_t) juce::jlimit (1, ticksKept, words[i + 1].getIntValue()),
                           (std::uint8_t) juce::jlimit (0, 127, words[i + 2].getIntValue()), (std::uint8_t) juce::jlimit (1, 127, words[i + 3].getIntValue()) });
    return finished (std::move (notes), name);
}
} // namespace omega::oxione
