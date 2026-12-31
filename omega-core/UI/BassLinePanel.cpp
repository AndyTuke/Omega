#include "UI/BassLinePanel.h"
#include "UI/PrintedWord.h"

namespace omega::bassline
{
using namespace omega::ui;
namespace
{
constexpr int sourceOfKey[] = { 0, 2, 1, 3 }; // INT, MIDI, USB, TRIG as clockSource has them
} // namespace

omega::ui::LedButton& BassLinePanel::key (int which, float px, float py, LedButton::Look look, int height, juce::Colour own, const juce::String& hint)
{
    const auto c = picture.spot (px, py);
    auto& k = led ({}, c.x, c.y, look, colour::accent, height).setLook (look, height).setBare().setRestColour (own);
    k.setHint (hint, &status);
    k.onDown = [this, which] (bool secondary) { pressed (which, secondary); };
    k.onUp = [this, which] { processor.release (which); };
    return k;
}

void BassLinePanel::light (int which, float px, float py)
{
    const auto c = picture.spot (px, py);
    lamp (c.x, c.y, lampColour, [this, which] { return (lights() >> which & 1u) != 0; }, 13);
}

void BassLinePanel::word (float l, float t, float r, float b, std::function<juce::String()> hint, std::function<void()> clicked)
{
    addCustom (std::make_unique<PrintedWord> (status, std::move (hint), std::move (clicked)), picture.box (l, t, r, b).toNearestInt());
}

void BassLinePanel::pressed (int which, bool secondary)
{
    if (const int number = numberOf (which); number > 0 && settingSync())
        return useSync (number);
    syncUntil = 0;
    if (processor.keysChoosePatterns())
    {
        if (const int number = numberOf (which); number > 0)
        {
            choosePattern (number, secondary);
            if (! secondary)
                processor.press (which); // TRACK WRITE needs to know of the same one chosen again
            return;
        }
        if (which == keyAccent || which == keySlide)
        {
            const int half = which == keySlide ? 8 : 0;
            setChoice ("pattern", choiceOf ("pattern") % 8 + half);
        }
    }
    processor.press (which);
}

void BassLinePanel::choosePattern (int number, bool asLast)
{
    const int now = choiceOf ("pattern");
    if (asLast)
        return setChoice ("patternLast", now % 8 == number - 1 ? 0 : number);
    setChoice ("patternLast", 0);
    setChoice ("pattern", now / 8 * 8 + number - 1);
}

void BassLinePanel::useSync (int number)
{
    if (number <= 4)
        setChoice ("clockSource", sourceOfKey[number - 1]);
    else
        setChoice ("clockRate", number - 5);
    syncUntil = juce::Time::getMillisecondCounter() + 3000;
}

std::uint32_t BassLinePanel::lights() const
{
    if (! settingSync())
        return processor.lights (juce::Time::getMillisecondCounter() / 250 % 2 == 0);
    std::uint32_t on = 1u << whiteKeys[(size_t) (4 + choiceOf ("clockRate"))];
    for (int i = 0; i < 4; ++i)
        if (sourceOfKey[i] == choiceOf ("clockSource"))
            on |= 1u << whiteKeys[(size_t) i];
    return on;
}

juce::String BassLinePanel::describePattern() const
{
    const int now = choiceOf ("pattern"), last = choiceOf ("patternLast");
    const auto half = juce::String (now < 8 ? "A" : "B");
    return juce::StringArray { "I", "II", "III", "IV" }[choiceOf ("group") / 2] + "-" + juce::String (now % 8 + 1) + half + (last > 0 ? " to " + juce::String (last) + half : juce::String());
}
} // namespace omega::bassline
