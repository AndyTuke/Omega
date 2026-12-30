#pragma once

#include <UI/NoteKeyEditor.h>

namespace omega::volcanubass
{
// Every place is in the pixels of the owner's picture, 1600 wide, and the same map is in tools/panel-art/render.py.
inline constexpr omega::ui::PictureMap picture { 0.0f, 0.0f, 1456.0f / 1600.0f, 640.0f / 957.0f };

namespace place
{
inline constexpr float rows[2] = { 290, 415 };                                    // the small knobs
inline constexpr float pitchX = 116, saturationX = 246, levelX = 374, attackX = 901, decayX = 1046, driveX = 1232, tempoX = 1369, volumeX = 1490;
inline constexpr float cutoffX = 569, cutoffY = 352, peakX = 759, peakY = 349;
inline constexpr float columns[8] = { 460, 605, 749, 895, 1040, 1185, 1329, 1474 }, buttonY = 547;
inline constexpr float keyX = 120, keyStep = 90.7f, keyY = 727, lampY = 871, socketY = 107;
inline constexpr float tubeLeft = 455, tubeTop = 38, tubeRight = 800, tubeBottom = 180;
// Ours, on the bare strip under the keys: the sequence's length, and which sixteen of its steps the keys are
inline const omega::ui::TouchKeyEditor::PageStrip pages { .y = 909, .lampY = 919, .ink = juce::Colour (0xffd4d6d8), .keyRest = juce::Colour (0xff9aa1ab), .keyLit = juce::Colour (0xffffb4aa), .lamp = juce::Colour (0xffff4a50), .keyHeight = 24 };
}

void printPanel (juce::Graphics&, const juce::String& title);

// The valve behind its glass, seen from above; its two halves glow with the sound.
class TubeWindow : public juce::Component
{
public:
    TubeWindow() { setInterceptsMouseClicks (false, false); }
    void setGlow (float g) { if (std::abs (g - glow) > 0.02f) { glow = g; repaint(); } }
    void paint (juce::Graphics&) override;

private:
    float glow = 0.0f;
};
} // namespace omega::volcanubass
