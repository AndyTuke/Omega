#include "UI/LabyrinthEditor.h"
#include "Audio/LabyrinthEngine.h"
#include "Plugin/LabyrinthProcessor.h"

#include <UI/Theme.h>

namespace omega::labyrinth
{
using namespace omega::ui;

namespace
{
constexpr int hostStepCount = 4;

// The tap-or-hold BUFFER button: a quick tap recalls the saved pattern, holding saves the current one.
class BufferHold : public juce::Timer
{
public:
    BufferHold (ButtonPulse& saveButton, ButtonPulse& recallButton) : save (saveButton), recall (recallButton) {}
    void pressed() { saved = false; startTimer (650); }
    void released()
    {
        stopTimer();
        if (! saved)
            recall.fire();
    }
    void timerCallback() override
    {
        stopTimer();
        saved = true;
        save.fire();
    }

private:
    ButtonPulse &save, &recall;
    bool saved = false;
};

struct Plate { juce::Rectangle<int> area; const char* title; };
} // namespace

// The painted backdrop: section plates and the printed labels that are not controls.
class LabyrinthEditor::Content : public juce::Component
{
public:
    void paint (juce::Graphics& g) override
    {
        g.fillAll (colour::window);

        const Plate plates[] =
        {
            { { 16, 56, 500, 366 },  "OSCILLATORS AND MIXER" },
            { { 16, 430, 500, 214 }, "SEQUENCER CONTROLS" },
            { { 526, 56, 376, 366 }, "WAVEFOLDER AND FILTER" },
            { { 526, 430, 376, 214 }, "BITS" },
            { { 912, 56, 322, 366 }, "OUTPUT" },
            { { 912, 430, 322, 214 }, "RANGE, TRIGGER MIX AND DECAY" },
            { { 1244, 56, 244, 588 }, "PATCH BAY" },
        };
        for (const auto& plate : plates)
        {
            g.setColour (colour::plate);
            g.fillRoundedRectangle (plate.area.toFloat(), 8.0f);
            g.setColour (colour::plateEdge);
            g.drawRoundedRectangle (plate.area.toFloat().reduced (0.5f), 8.0f, 1.0f);
            g.setColour (colour::textDim);
            g.setFont (juce::Font (juce::FontOptions (size::titleFont - 2.0f)));
            g.drawText (plate.title, plate.area.getX() + 12, plate.area.getY() + 4, plate.area.getWidth() - 24, 14,
                        juce::Justification::centredLeft);
        }

        g.setColour (colour::text);
        g.setFont (juce::Font (juce::FontOptions (22.0f)));
        g.drawText ("OMEGA  LABYRINTH", 20, 8, 400, 36, juce::Justification::centredLeft);
        g.setColour (colour::textDim);
        g.setFont (juce::Font (juce::FontOptions (11.0f)));
        g.drawText ("parallel generative synthesizer", 250, 8, 300, 36, juce::Justification::centredLeft);

        // Step numbers between the two rows of lights, and which row is which sequencer.
        g.setFont (juce::Font (juce::FontOptions (10.0f)));
        const float pitch = (240.0f - 34.0f) / 8.0f;
        for (int i = 0; i < 8; ++i)
            g.drawText (juce::String (i + 1), (int) (650.0f + pitch * ((float) i + 0.5f)) - 10, 541, 20, 14, juce::Justification::centred);
        g.setColour (colour::text);
        g.setFont (juce::Font (juce::FontOptions (size::labelFont)));
        g.drawText ("SEQ1", 650, 471, 60, 14, juce::Justification::centredLeft);
        g.drawText ("SEQ2", 650, 561, 60, 14, juce::Justification::centredLeft);

        g.setColour (colour::textDim);
        g.setFont (juce::Font (juce::FontOptions (10.0f)));
        g.drawText ("ORDER", 670, 188, 200, 14, juce::Justification::centred);

        // The MIDI input is the host's MIDI, not a cable target: shown where the hardware has its jack.
        g.drawText ("MIDI IN", 1247, 556, 56, 14, juce::Justification::centred);
        g.drawText ("(host)", 1247, 568, 56, 14, juce::Justification::centred);
    }
};

LabyrinthEditor::LabyrinthEditor (LabyrinthProcessor& p)
    : EditorBase (p), processor (p), content (std::make_unique<Content>())
{
    setLookAndFeel (&lookAndFeel);

    content->setSize (referenceWidth, referenceHeight);
    addAndMakeVisible (*content);

    // Oscillators and mixer.
    addKnob (vcoFreq, "VCO FREQUENCY", 96, 140, 112);
    addKnob (vcoEg1Amt, "EG1 AMT", 226, 112, 56);
    addKnob (vcoSeq1Amt, "SEQ1 AMT", 316, 112, 56);
    addKnob (modVcoFmAmt, "MOD > VCO FM AMT", 271, 215, 56);
    addKnob (modVcoFreq, "MOD VCO FREQ", 96, 335, 112);
    addKnob (modVcoEg1Amt, "EG1 AMT", 226, 310, 56);
    addKnob (modVcoSeq2Amt, "SEQ2 AMT", 316, 310, 56);
    addKnob (vcoLvl, "VCO LVL", 430, 96, 52);
    addKnob (ringModLvl, "RING MOD LVL", 430, 168, 52);
    addKnob (modVcoLvl, "MOD VCO LVL", 430, 240, 52);
    addKnob (noiseLvl, "NOISE LVL", 430, 312, 52);
    addKnob (noiseTone, "NOISE TONE", 430, 384, 52);

    // Wavefolder and filter.
    addKnob (vcwFold, "VCW FOLD", 610, 140, 112);
    addKnob (vcwEg1Amt, "EG1 / CV AMT", 735, 112, 56);
    addKnob (vcwSeq1Amt, "SEQ1 AMT", 840, 112, 56);
    addKnob (vcfCutoff, "VCF CUTOFF", 610, 335, 112);
    addKnob (vcfEg1Amt, "EG1 / CV AMT", 735, 310, 56);
    addKnob (vcfSeq2Amt, "SEQ2 AMT", 840, 310, 56);

    // Output.
    addKnob (vcwBias, "VCW BIAS", 970, 140, 84);
    addKnob (blend, "BLEND", 1072, 140, 84);
    addKnob (volume, "VOLUME", 1175, 140, 84);
    addKnob (resonance, "RESONANCE", 970, 335, 84);
    addKnob (filterMode, "FILTER MODE", 1072, 335, 84);
    addKnob (uMix1Lvl, "U MIX 1 LVL", 1175, 335, 84);

    // Range, trigger mix and decays.
    addKnob (seq1CvRange, "SEQ1 CV RANGE", 970, 490, 48);
    addKnob (seq2CvRange, "SEQ2 CV RANGE", 970, 585, 48);
    addKnob (egTrigMix, "EG TRIG MIX", 1072, 535, 84);
    addKnob (eg1Decay, "EG1 DECAY", 1175, 490, 48);
    addKnob (eg2Decay, "EG2 (VCA) DECAY", 1175, 585, 48);

    // Sequencer controls.
    addKnob (tempo, "TEMPO", 170, 525, 88);
    addKnob (corrupt1, "CORRUPT", 590, 500, 52);
    addKnob (corrupt2, "CORRUPT", 590, 590, 52);
    addHold ("trigger", "TRIGGER", 60, 470, 40);
    addToggle ("run", "RUN / STOP", 60, 555);

    addBufferButton (278, 446);
    addPress ("length1", "LENGTH", 336, 446);
    addPress ("bitShift1", "BIT SHIFT", 394, 446);
    addHold ("bitFlip1", "BIT FLIP", 470, 446);
    addPress ("reset", "RESET", 278, 510);
    addToggle ("chain", "CHAIN SEQ", 336, 510, 56);
    addPress ("clearSeq", "CLEAR", 394, 510);
    addPress ("advance", "ADVANCE", 278, 574);
    addPress ("length2", "LENGTH", 336, 574);
    addPress ("bitShift2", "BIT SHIFT", 394, 574);
    addHold ("bitFlip2", "BIT FLIP", 470, 574);

    addScaleAndHostButtons();
    addOrderButtons();
    addSequencerRows();
    addPatchBay();

    status.setBounds (12, referenceHeight - size::statusHeight - 2, referenceWidth - 24, size::statusHeight);
    content->addAndMakeVisible (status);

    setResizable (true, false);
    getConstrainer()->setFixedAspectRatio ((double) referenceWidth / (double) referenceHeight);
    setResizeLimits (referenceWidth / 2, referenceHeight / 2, referenceWidth * 2, referenceHeight * 2);
    setSize (referenceWidth * 4 / 5, referenceHeight * 4 / 5);

    checkNothingOverlaps();
}

LabyrinthEditor::~LabyrinthEditor()
{
    setLookAndFeel (nullptr);
}

void LabyrinthEditor::resized()
{
    const float scale = (float) getWidth() / (float) referenceWidth;
    content->setBounds (0, 0, referenceWidth, referenceHeight);
    content->setTransform (juce::AffineTransform::scale (scale));
}

juce::RangedAudioParameter* LabyrinthEditor::parameter (const juce::String& id) const
{
    auto* p = processor.getState().getParameter (id);
    jassert (p != nullptr);
    return p;
}

int LabyrinthEditor::choiceOf (const juce::String& id) const
{
    auto* p = parameter (id);
    return (int) std::lround (p->convertFrom0to1 (p->getValue()));
}

void LabyrinthEditor::setChoice (const juce::String& id, int choice)
{
    auto* p = parameter (id);
    p->beginChangeGesture();
    p->setValueNotifyingHost (p->convertTo0to1 ((float) choice));
    p->endChangeGesture();
}

void LabyrinthEditor::watch (const juce::String& id, std::function<void (float)> onChange)
{
    watchers.push_back (std::make_unique<juce::ParameterAttachment> (*parameter (id), std::move (onChange)));
    watchers.back()->sendInitialUpdate();
}

void LabyrinthEditor::addKnob (int knob, const juce::String& label, int x, int y, int diameter)
{
    auto k = std::make_unique<PanelKnob> (processor.getState(), knobSpecs[(size_t) knob].id, label, diameter, status);
    k->setBounds (PanelKnob::boundsFor ({ x, y }, diameter, label));
    content->addAndMakeVisible (*k);
    knobs.push_back (std::move (k));
}

LedButton& LabyrinthEditor::addLed (const juce::String& label, int x, int y, juce::Colour colour, int width, int led)
{
    auto b = std::make_unique<LedButton> (label, colour, led);
    b->setBounds (x - width / 2, y, width, led + 2 * size::labelHeight);
    b->setHint (label, &status);
    content->addAndMakeVisible (*b);
    leds.push_back (std::move (b));
    return *leds.back();
}

void LabyrinthEditor::addToggle (const juce::String& id, const juce::String& label, int x, int y, int width)
{
    auto& b = addLed (label, x, y, colour::accent, width);
    b.setHint (parameter (id)->getName (60) + ": click to switch", &status);
    b.onDown = [this, id] (bool) { setChoice (id, choiceOf (id) == 0 ? 1 : 0); };
    watch (id, [&b] (float v) { b.setLit (v > 0.5f); });
}

void LabyrinthEditor::addHold (const juce::String& id, const juce::String& label, int x, int y, int led)
{
    auto& b = addLed (label, x, y, colour::accent, 60, led);
    b.setHint (label + ": held while pressed", &status);
    auto* p = parameter (id);
    b.onDown = [p] (bool) { p->beginChangeGesture(); p->setValueNotifyingHost (1.0f); };
    b.onUp = [p] { p->setValueNotifyingHost (0.0f); p->endChangeGesture(); };
    watch (id, [&b] (float v) { b.setLit (v > 0.5f); });
}

void LabyrinthEditor::addPress (const juce::String& id, const juce::String& label, int x, int y)
{
    pulses.push_back (std::make_unique<ButtonPulse> (processor.getState(), id));
    auto* pulse = pulses.back().get();
    auto& b = addLed (label, x, y, colour::accent, 56);
    b.setHint (label + ": press", &status);
    b.onDown = [pulse] (bool) { pulse->fire(); };
}

void LabyrinthEditor::addBufferButton (int x, int y)
{
    pulses.push_back (std::make_unique<ButtonPulse> (processor.getState(), "bufferSave"));
    auto* save = pulses.back().get();
    pulses.push_back (std::make_unique<ButtonPulse> (processor.getState(), "bufferRecall"));
    auto* recall = pulses.back().get();
    auto hold = std::make_shared<BufferHold> (*save, *recall);

    auto& b = addLed ("BUFFER", x, y, colour::accent, 56);
    b.setHint ("BUFFER: tap to recall the saved pattern, hold to save the current one", &status);
    b.onDown = [hold] (bool) { hold->pressed(); };
    b.onUp = [hold] { hold->released(); };
    keepAlive.push_back (hold);
}

void LabyrinthEditor::addOrderButtons()
{
    // Left to right as printed on the original: VCW then VCF, parallel, VCF then VCW.
    struct Entry { const char* label; int choice; int x; };
    const Entry entries[] = { { "VCW > VCF", 1, 710 }, { "PARALLEL", 0, 782 }, { "VCF > VCW", 2, 854 } };

    auto group = std::make_shared<std::vector<LedButton*>>();
    for (const auto& e : entries)
    {
        auto& b = addLed (e.label, e.x, 206, colour::playHead, 72);
        b.setHint (juce::String ("ORDER: ") + e.label, &status);
        const int choice = e.choice;
        b.onDown = [this, choice] (bool) { setChoice ("order", choice); };
        group->push_back (&b);
    }
    watch ("order", [group] (float v)
    {
        // The three buttons are in the same order as the entries above.
        static constexpr int choices[] = { 1, 0, 2 };
        for (size_t i = 0; i < group->size(); ++i)
            (*group)[i]->setLit ((int) std::lround (v) == choices[i]);
    });
}

void LabyrinthEditor::addScaleAndHostButtons()
{
    // Quantiser scale: one light that steps through the sixteen scales, the name printed under it.
    {
        auto& b = addLed ("SCALE", 470, 510, colour::playHead, 88);
        b.setHint ("SCALE: click or scroll for the next scale, right-click or shift-click for the previous", &status);
        const int count = (int) parameter ("scale")->getNumSteps();
        const auto step = [this, count] (int direction) { setChoice ("scale", (choiceOf ("scale") + direction + count) % count); };
        b.onDown = [step] (bool secondary) { step (secondary ? -1 : 1); };
        b.onWheel = step;
        watch ("scale", [this, &b] (float) { b.setLit (true); b.setReadout (parameter ("scale")->getCurrentValueAsText()); });
    }

    // Setup switches along the top.
    {
        auto& sync = addLed ("HOST SYNC", 1010, 4, colour::accent, 76);
        sync.setHint ("HOST SYNC: step the sequencers from the host's tempo and position instead of TEMPO", &status);
        sync.onDown = [this] (bool) { setChoice ("hostSync", choiceOf ("hostSync") == 0 ? 1 : 0); };
        watch ("hostSync", [&sync] (float v) { sync.setLit (v > 0.5f); });

        auto& steps = addLed ("STEPS / BEAT", 1100, 4, colour::accent, 76);
        steps.setHint ("STEPS / BEAT: how many sequencer steps fit in a beat when synced to the host", &status);
        steps.setLit (true);
        const auto cycle = [this] (int direction) { setChoice ("hostSteps", (choiceOf ("hostSteps") + direction + hostStepCount) % hostStepCount); };
        steps.onDown = [cycle] (bool secondary) { cycle (secondary ? -1 : 1); };
        steps.onWheel = cycle;
        watch ("hostSteps", [this, &steps] (float) { steps.setReadout (parameter ("hostSteps")->getCurrentValueAsText()); });

        auto& uni = addLed ("CV 0 TO +5", 1190, 4, colour::accent, 76);
        uni.setHint ("CV 0 TO +5: sequencer CV outputs 0 to +5 V instead of -5 to +5 V", &status);
        uni.onDown = [this] (bool) { setChoice ("unipolar", choiceOf ("unipolar") == 0 ? 1 : 0); };
        watch ("unipolar", [&uni] (float v) { uni.setLit (v > 0.5f); });
    }
}

void LabyrinthEditor::addSequencerRows()
{
    for (int bank = 0; bank < 2; ++bank)
    {
        rows.push_back (std::make_unique<StepRow> ([this, bank] { return processor.bankView (bank); },
                                                   [this, bank] { return processor.triggerCount (bank); }));
        rows.back()->setBounds (650, bank == 0 ? 487 : 577, 240, 30);
        content->addAndMakeVisible (*rows.back());
    }
}

void LabyrinthEditor::addPatchBay()
{
    patchPanel = std::make_unique<PatchPanel> (processor.getState(), LabyrinthEngine::makePatchBay(), "cable.", status);
    patchPanel->setBounds (0, 0, referenceWidth, referenceHeight);

    const auto layout = LabyrinthEngine::makePatchBay();
    const int columnX[] = { 1275, 1333, 1391, 1449 };

    // Four columns by eight rows, as the manual lists them; "" is a blank (the MIDI input has no cable).
    struct Slot { bool output; const char* id; };
    const Slot grid[8][4] =
    {
        { { false, "vco1VOct" }, { false, "modVcoSync" }, { false, "modVco1VOct" }, { true, "vca" } },
        { { false, "blend" },    { true, "modVco" },      { true, "noise" },        { true, "mixer" } },
        { { false, "vcwIn" },    { false, "fold" },       { false, "vcwVcaCv" },    { true, "eg1" } },
        { { false, "vcfIn" },    { false, "cutoff" },     { false, "vcfVcaCv" },    { true, "eg2" } },
        { { false, "uMix1" },    { false, "uMix2" },      { true, "uMix12" },       { false, "eg2Trig" } },
        { { false, "clock1" },   { false, "bitFlip1" },   { true, "seq1Cv" },       { true, "seq1Trig" } },
        { { false, "clock2" },   { false, "bitFlip2" },   { true, "seq2Cv" },       { true, "seq2Trig" } },
        { { false, "" },         { false, "trigger" },    { false, "reset" },       { true, "clock" } },
    };

    for (int row = 0; row < 8; ++row)
        for (int col = 0; col < 4; ++col)
        {
            const auto& slot = grid[row][col];
            if (slot.id[0] == '\0')
                continue;
            const juce::Point<int> centre { columnX[col], 96 + 68 * row };
            if (slot.output)
                patchPanel->placeOutput (layout.findOutput (slot.id), centre);
            else
                patchPanel->placeInput (layout.findInput (slot.id), centre);
        }

    content->addAndMakeVisible (*patchPanel);
}

void LabyrinthEditor::checkNothingOverlaps() const
{
#if JUCE_DEBUG
    // Controls must never overlap (owner's rule); this fails loudly in a debug build if a layout edit breaks it.
    std::vector<juce::Rectangle<int>> boxes;
    for (const auto& k : knobs) boxes.push_back (k->getBounds());
    for (const auto& l : leds) boxes.push_back (l->getBounds());
    for (const auto& r : rows) boxes.push_back (r->getBounds());
    for (size_t i = 0; i < boxes.size(); ++i)
        for (size_t j = i + 1; j < boxes.size(); ++j)
            jassert (! boxes[i].intersects (boxes[j]));
#endif
}
} // namespace omega::labyrinth
