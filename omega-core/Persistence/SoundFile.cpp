#include "Persistence/SoundFile.h"

#include <juce_audio_formats/juce_audio_formats.h>

#include <algorithm>
#include <cmath>
#include <memory>

namespace omega
{
juce::Result readSoundFile (const juce::File& file, double rate, double longestSeconds, std::vector<float>& into)
{
    juce::AudioFormatManager formats;
    formats.registerBasicFormats();
    const std::unique_ptr<juce::AudioFormatReader> reader (formats.createReaderFor (file));
    if (reader == nullptr || reader->sampleRate <= 0.0 || reader->lengthInSamples <= 0)
        return juce::Result::fail ("This file cannot be read as sound");
    if ((double) reader->lengthInSamples > longestSeconds * reader->sampleRate)
        return juce::Result::fail ("A sample can be " + juce::String (longestSeconds) + " seconds long at most");

    // Both sides together.
    juce::AudioBuffer<float> read ((int) reader->numChannels, (int) reader->lengthInSamples);
    if (! reader->read (&read, 0, read.getNumSamples(), 0, true, true))
        return juce::Result::fail ("This file cannot be read as sound");
    std::vector<float> mono ((std::size_t) read.getNumSamples(), 0.0f);
    const int channels = juce::jmin (2, read.getNumChannels());
    for (int c = 0; c < channels; ++c)
        for (std::size_t i = 0; i < mono.size(); ++i)
            mono[i] += read.getSample (c, (int) i) / (float) channels;
    into = resampled (mono, reader->sampleRate, rate);
    return juce::Result::ok();
}

std::vector<float> resampled (const std::vector<float>& in, double from, double to)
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
