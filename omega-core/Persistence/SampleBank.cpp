#include "Persistence/SampleBank.h"
#include "Persistence/SoundFile.h"

#include <algorithm>
#include <cmath>

namespace omega
{
namespace
{
const juce::Identifier samplesType { "samples" }, sampleType { "sample" }, placeProperty { "place" }, nameProperty { "name" }, soundProperty { "sound" };
constexpr double longestSeconds = 65.0;
} // namespace

SampleBank::SampleBank (int numPlaces, double sampleRate, std::size_t most, std::function<View (int)> sound)
    : rate (sampleRate), mostBytes (most), machineSound (std::move (sound))
{
    for (int i = 0; i < numPlaces; ++i)
        places.push_back (std::make_unique<Place>());
}

SampleBank::~SampleBank()
{
    for (auto& p : places)
        for (auto* s : { p->coming.load(), p->done.load(), p->playing })
            delete s;
}

void SampleBank::offer (Place& p, std::unique_ptr<Sound> sound)
{
    p.isReady = true;
    delete p.coming.exchange (sound.release(), std::memory_order_acq_rel); // one the audio thread never took
    hasNew.store (true, std::memory_order_release);
}

void SampleBank::ensure (int place)
{
    if (! juce::isPositiveAndBelow (place, (int) places.size()))
        return;
    auto& p = *places[(std::size_t) place];
    {
        const juce::ScopedLock locked (lock);
        if (p.isReady)
            return;
    }
    const auto ours = machineSound (place); // may take a while, so not under the lock
    const juce::ScopedLock locked (lock);
    if (! p.isReady)
        offer (p, std::make_unique<Sound> (Sound { {}, ours }));
}

void SampleBank::clearLocked (int place)
{
    auto& p = *places[(std::size_t) place];
    if (p.saved.isEmpty())
        return;
    p.name = p.saved = {};
    p.length = 0;
    offer (p, std::make_unique<Sound> (Sound { {}, machineSound (place) }));
}

void SampleBank::clear (int place)
{
    const juce::ScopedLock locked (lock);
    if (juce::isPositiveAndBelow (place, (int) places.size()))
        clearLocked (place);
}

juce::String SampleBank::nameOf (int place) const
{
    const juce::ScopedLock locked (lock);
    return juce::isPositiveAndBelow (place, (int) places.size()) ? places[(std::size_t) place]->name : juce::String();
}

SampleBank::Values SampleBank::valuesOf (int place) const
{
    juce::String saved;
    {
        const juce::ScopedLock locked (lock);
        saved = places[(std::size_t) place]->saved;
    }
    if (saved.isNotEmpty())
        return decoded (saved);
    const auto ours = machineSound (place);
    return { ours.begin(), ours.end() };
}

int SampleBank::ownLength (int place) const
{
    const juce::ScopedLock locked (lock);
    return places[(std::size_t) place]->length;
}

void SampleBank::tidy()
{
    for (auto& p : places)
        delete p->done.exchange (nullptr, std::memory_order_acq_rel);
}

juce::Result SampleBank::load (int place, const juce::File& file)
{
    std::vector<float> atOurRate;
    if (const auto result = readSoundFile (file, rate, longestSeconds, atOurRate); result.failed())
        return result;
    Values values (atOurRate.size());
    std::transform (atOurRate.begin(), atOurRate.end(), values.begin(), [] (float v)
                    { return std::isfinite (v) ? (std::int16_t) juce::roundToInt (32767.0f * juce::jlimit (-1.0f, 1.0f, v)) : std::int16_t {}; });
    return load (place, file.getFileNameWithoutExtension(), std::move (values));
}

juce::Result SampleBank::load (int place, const juce::String& name, Values values)
{
    if (! juce::isPositiveAndBelow (place, (int) places.size()) || values.empty())
        return juce::Result::fail ("There is nothing in this sample");
    const auto saved = encoded (values);
    if (saved.isEmpty())
        return juce::Result::fail ("This sample cannot be saved with the project");

    const juce::ScopedLock locked (lock);
    std::size_t bytes = (std::size_t) saved.length();
    for (int i = 0; i < (int) places.size(); ++i)
        if (i != place)
            bytes += (std::size_t) places[(std::size_t) i]->saved.length();
    if (bytes > mostBytes)
        return juce::Result::fail ("The memory is full: your own samples can take up " + juce::File::descriptionOfSizeInBytes ((juce::int64) mostBytes));

    auto& p = *places[(std::size_t) place];
    p.name = name.isEmpty() ? juce::String ("Sample") : name;
    p.saved = saved;
    p.length = (int) values.size();
    auto sound = std::make_unique<Sound>();
    sound->values = std::move (values);
    sound->view = sound->values;
    offer (p, std::move (sound));
    return juce::Result::ok();
}

void SampleBank::write (juce::ValueTree& state) const
{
    juce::ValueTree all (samplesType);
    {
        const juce::ScopedLock locked (lock);
        for (int i = 0; i < (int) places.size(); ++i)
            if (const auto& p = *places[(std::size_t) i]; p.saved.isNotEmpty())
                all.appendChild ({ sampleType, { { placeProperty, i }, { nameProperty, p.name }, { soundProperty, p.saved } } }, nullptr);
    }
    state.removeChild (state.getChildWithName (samplesType), nullptr); // a state once loaded still has those
    state.appendChild (all, nullptr); // with none in it too: that says there were none
}

bool SampleBank::isIn (const juce::ValueTree& state) { return state.getChildWithName (samplesType).isValid(); }

void SampleBank::read (const juce::ValueTree& state)
{
    const auto all = state.getChildWithName (samplesType);
    if (! all.isValid())
        return;
    for (int i = 0; i < (int) places.size(); ++i)
    {
        const auto one = all.getChildWithProperty (placeProperty, i);
        const auto saved = one[soundProperty].toString();
        {
            const juce::ScopedLock locked (lock);
            if (saved.isNotEmpty() && places[(std::size_t) i]->saved == saved)
            {
                places[(std::size_t) i]->name = one[nameProperty].toString();
                continue;
            }
        }
        if (saved.isEmpty() || load (i, one[nameProperty].toString(), decoded (saved)).failed())
            clear (i);
    }
}

// FLAC knows nothing of a machine's odd rate, so the file says 32 kHz; the place it is in says what it is.
juce::String SampleBank::encoded (const Values& values) const
{
    juce::MemoryBlock block;
    {
        std::unique_ptr<juce::OutputStream> stream = std::make_unique<juce::MemoryOutputStream> (block, false);
        juce::FlacAudioFormat flac;
        const auto writer = flac.createWriterFor (stream, juce::AudioFormatWriterOptions().withSampleRate (32000.0).withNumChannels (1).withBitsPerSample (16).withQualityOptionIndex (5));
        if (writer == nullptr)
            return {};
        std::vector<int> wide (values.size());
        std::transform (values.begin(), values.end(), wide.begin(), [] (std::int16_t v) { return (int) v * 65536; }); // left-justified
        const int* channels[] { wide.data(), nullptr };
        if (! writer->write (channels, (int) wide.size()))
            return {};
    }
    return juce::Base64::toBase64 (block.getData(), block.getSize());
}

SampleBank::Values SampleBank::decoded (const juce::String& saved) const
{
    juce::MemoryOutputStream block;
    if (! juce::Base64::convertFromBase64 (block, saved))
        return {};
    juce::FlacAudioFormat flac;
    const std::unique_ptr<juce::AudioFormatReader> reader (flac.createReaderFor (new juce::MemoryInputStream (block.getMemoryBlock(), true), true));
    if (reader == nullptr || reader->numChannels != 1 || reader->bitsPerSample != 16 || reader->lengthInSamples <= 0 || (double) reader->lengthInSamples > longestSeconds * rate)
        return {};
    std::vector<int> wide ((std::size_t) reader->lengthInSamples);
    int* channels[] { wide.data() };
    if (! reader->read (channels, 1, 0, (int) wide.size(), false))
        return {};
    Values values (wide.size());
    std::transform (wide.begin(), wide.end(), values.begin(), [] (int v) { return (std::int16_t) (v / 65536); });
    return values;
}
} // namespace omega
