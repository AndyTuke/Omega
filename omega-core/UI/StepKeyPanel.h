#pragma once

#include "Plugin/RhythmBoxProcessor.h"
#include "UI/PanelEditor.h"
#include "UI/PanelPrinter.h"

#include <optional>
#include <utility>

namespace omega::ui
{
// The lower half of a rhythm box by Behringer: every one has the same sixteen step keys, SCALE switch, BAR row, CLEAR,
// START / STOP, PATTERN group, SYNC and TAP, each in its own places. This makes them and says what they do. Where the
// original wants two keys held at once, a mouse clicks the word printed between them (RAND, SYNC) or one key after the
// other; the bar keys' words (1 to 4, CPY, PST, DEL) are clicked too. With MODE at one of its TRACK places the same keys play and
// write songs, as the words in frames say: WRITE / NEXT, D.S., D.C., BAR RESET and the bar numbers.
class StepKeyPanel : public PanelEditor
{
protected:
    using Place = juce::Point<float>; // on the picture the panel is measured from
    using Box = juce::Rectangle<float>;
    struct Layout
    {
        PictureMap picture;
        Place clear, start, startLamp, group, groupOne, groupTwo, tap, scale, function;
        Box randWord, syncWord, lastStepWord; // in the picture's pixels, like the places
        float firstKey, keyPitch, lampRow, keyRow;
        Box (*barBox) (int key); // in the panel's own
        void (*paintBarWord) (juce::Graphics&, int key, bool chosen);
        juce::Colour keys[16], functionKey, clearKey, startKey, groupKey, tapKey;
    };
    enum class Armed { nothing, clear, lastStep, sync }; // what the next key does

    StepKeyPanel (RhythmBoxProcessor&, const Layout&);
    void buildKeys();
    void start(); // call last

    // ---- What a product adds. While the keys do something else than choose and write patterns:
    virtual bool isWriting() const = 0;                                   // else they choose patterns
    virtual bool canEdit() const { return true; }                         // else no pattern of the player's own is on show, and none is changed
    virtual bool useKey (int, bool) { return false; }                     // key, right-click: true when the product has used it
    virtual juce::String otherKeyHint (int) const { return {}; }
    virtual std::optional<std::uint32_t> otherLights() const { return {}; }
    virtual bool useFunction() { return false; }
    virtual juce::String otherFunctionHint() const { return {}; }
    virtual std::optional<bool> otherFunctionLight() const { return {}; }
    virtual bool useClear() { return false; }
    virtual juce::String otherClearHint() const { return {}; }
    virtual void changeGroup();
    virtual bool isSecondGroup() const { return processor.selectedPattern() >= 16; }
    virtual juce::String groupHint() const = 0;
    virtual void refreshMore() {}

    // ---- For making a product's own controls
    juce::Point<int> spot (Place p) const { return layout.picture.spot (p.x, p.y); }
    // A word printed on the panel that can be clicked. area is in the picture's pixels.
    void word (Box area, std::function<juce::String()> hint, std::function<void()> clicked);
    juce::Rectangle<int> onPanel (Box b) const { return layout.picture.box (b.getX(), b.getY(), b.getRight(), b.getBottom()).toNearestInt(); }
    void refresh();
    void arm (Armed);
    static juce::String trackPlayHint();
    static juce::String trackWriteHint();
    juce::String describePattern() const;
    static juce::String ownPatternsOnly (const juce::String& what);

    static inline const juce::Colour redLight { 0xffff3040 }, greenLight { 0xff40e060 }, powerLight { 0xffffc21a };

private:
    using SongMode = omega::RhythmBoxProcessor::SongMode;
    // ---- With MODE at TRACK
    bool inSong() const { return processor.songMode() != SongMode::none; }
    void goToBar (int);
    void pressInSong (int key); // a number, or one of the words after them
    void clearInSong();
    void tapInSong();
    void signInSong();
    int shownBarNumber() const; // from 1
    std::uint32_t songLights() const;
    juce::String songKeyHint (int key, bool isBarWord = false) const;
    juce::String describeSong() const;

    void addTransport();
    void addSteps();
    void stepPressed (int key, bool secondary);
    void barWordPressed (int key);
    void showPage (int);
    void edit (const DrumPattern&);
    void randomise();
    std::uint32_t stepLights() const;
    juce::String stepHint (int key) const;
    juce::String barHint (int key) const;

    RhythmBoxProcessor& processor;
    const Layout layout;
    LedButton *clearKey = nullptr, *functionKey = nullptr;
    std::function<void()> refreshScale, refreshBars;
    int page = 0; // which sixteen of up to 64 steps the keys show
    std::pair<int, bool> shownBar { -1, false };
    Armed armed = Armed::nothing;
    omega::DrumSongWriter writer;
    std::pair<SongMode, int> shownSong { SongMode::none, -1 };
    int typed = 0, copiedBar = -1;
};
} // namespace omega::ui
