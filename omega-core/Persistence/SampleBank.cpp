#include "Persistence/SampleBank.h"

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

void SampleBank::tidy()
{
    for (auto& p : places)
        delete p->done.exchange (nullptr, std::memory_order_acq_rel);
}

juce::Result SampleBank::load (int place, const juce::File& file)
{
    juce::AudioFormatManager formats;
    formats.registerBasicFormats();
    const std::unique_ptr<juce::AudioFormatReader> reader (formats.createReaderFor (file));
    if (reader == nullptr || reader->sampleRate <= 0.0 || reader->lengthInSamples <= 0)
        return juce::Result::fail ("This file cannot be read as sound");
    if ((double) reader->lengthInSamples > longestSeconds * reader->sampleRate)
        return juce::Result::fail ("A sample can be 65 seconds long at most");

    // Both sides together, as the machine has one.
    juce::AudioBuffer<float> read ((int) reader->numChannels, (int) reader->lengthInSamples);
    if (! reader->read (&read, 0, read.getNumSamples(), 0, true, true))
        return juce::Result::fail ("This file cannot be read as sound");
    std::vector<float> mono ((std::size_t) read.getNumSamples(), 0.0f);
    const int channels = juce::jmin (2, read.getNumChannels());
    for (int c = 0; c < channels; ++c)
        for (std::size_t i = 0; i < mono.size(); ++i)
            mono[i] += read.getSample (c, (int) i) / (float) channels;

    const auto atOurRate = resampled (mono, reader->sampleRate, rate);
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

std::vector<float> SampleBank::resampled (const std::vector<float>& in, double from, double to)
{
    if (in.empty() || from == to)
        return in;
    // Each new value is a weighted sum round its place in the old ones: a low-pass (a sinc under a Kaiser window), cut just
    // under half the lower rate.
    const double share = 0.96 * std::min (1.0, to / from), reach = 24.0 / share;
    constexpr double beta = 8.0, pi = juce::MathConstants<double>::pi;
    const auto bessel = [] (double x) { double sum = 1.0, term = 1.0; for (int k = 1; k < 30; ++k) { term *= (x / (2.0 * k)) * (x / (2.0 * k)); sum += term; } return sum; };
    constexpr int fine = 512; // the weights, worked out once at so many places to a zero crossing
    std::vector<float> weights ((std::size_t) (24 * fine + 2), 0.0f);
    for (int i = 0; i <= 24 * fine; ++i)
    {
        const double x = (double) i / fine, across = x / 24.0;
        weights[(std::size_t) i] = (float) ((i == 0 ? 1.0 : std::sin (pi * x) / (pi * x)) * bessel (beta * std::sqrt (std::max (0.0, 1.0 - across * across))) / bessel (beta));
    }

    std::vector<float> out ((std::size_t) std::max (1.0, std::floor ((double) in.size() * to / from)));
    for (std::size_t n = 0; n < out.size(); ++n)
    {
        const double place = (double) n * from / to;
        const auto first = (std::int64_t) std::max (0.0, std::ceil (place - reach)), last = std::min ((std::int64_t) in.size() - 1, (std::int64_t) std::floor (place + reach));
        double sum = 0.0;
        for (auto i = first; i <= last; ++i)
        {
            const double at = std::fabs ((double) i - place) * share * fine;
            const auto whole = (std::size_t) at;
            const double part = at - (double) whole;
            sum += in[(std::size_t) i] * ((1.0 - part) * weights[whole] + part * weights[whole + 1]);
        }
        out[n] = (float) (share * sum);
    }
    return out;
}
} // namespace omega
