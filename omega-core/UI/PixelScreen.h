#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <array>
#include <vector>

namespace omega::ui
{
// A small screen of dots, as an OLED. It is written to dot by dot, in its own five by seven letters, and shown with show().
class PixelScreen : public juce::Component
{
public:
    PixelScreen (int width, int height, juce::Colour light);

    // ---- Writing. Nothing is seen before show(). on = false writes dark on lit.
    void clear();
    void dot (int x, int y, bool on = true);
    void box (int x, int y, int width, int height, bool on = true);          // filled
    void line (int x, int y, int length, bool across, bool on = true);
    void write (const juce::String&, int x, int y, bool on = true, int size = 1); // its top left corner; size 2: letters twice as big
    static int widthOf (const juce::String& text, int size = 1) { return text.isEmpty() ? 0 : (text.length() * 6 - 1) * size; }
    void writeRight (const juce::String& text, int right, int y, bool on = true, int size = 1) { write (text, right - widthOf (text, size), y, on, size); }
    void writeCentre (const juce::String& text, int x, int y, bool on = true, int size = 1) { write (text, x - widthOf (text, size) / 2, y, on, size); }
    void show();
    static const std::array<unsigned char, 5>& letter (int character); // five columns, the top dot in the lowest bit

    void paint (juce::Graphics&) override;

private:
    const int across, down;
    const juce::Colour light;
    std::vector<bool> dots, shown;
};
} // namespace omega::ui
