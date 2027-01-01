#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <array>
#include <span>
#include <string>

namespace omega::ui
{
// A display of rows of characters, each of five by eight dots with a gap round it, dark on a lit ground: what most machines of
// the 1980s had. Characters below the space are signs of the product's own, a column to a byte, the top dot in the lowest bit.
class CharacterScreen : public juce::Component
{
public:
    using Sign = std::array<unsigned char, 5>;
    CharacterScreen (int columns, int rows, std::span<const Sign> ownSigns, juce::Colour ground, juce::Colour dots);

    void show (const std::string& characters, int cursorAt = -1); // row after row; the cursor is a line under one of them
    void paint (juce::Graphics&) override;

private:
    const int columns, rows;
    const std::span<const Sign> signs;
    const juce::Colour ground, ink;
    std::string shown;
    int cursor = -1;
};
} // namespace omega::ui
