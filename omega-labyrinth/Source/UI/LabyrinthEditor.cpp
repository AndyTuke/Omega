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

struct PrintedLabel { juce::String text; int x, y; float size; };
} // namespace

// The painted backdrop: the black panel between its walnut cheeks, and everything printed on it.
class LabyrinthEditor::Content : public juce::Component
{
public:
    std::vector<PrintedLabel> labels;

    void paint (juce::Graphics& g) override
    {
        g.fillAll (colour::window);
        paintPanel (g);
        paintWood (g);
        paintScrews (g);
        paintLines (g);
        paintLegends (g);
        paintPatchBayPrinting (g);

        g.setColour (colour::text);
        for (const auto& l : labels)
        {
            g.setFont (panelFont (l.size));
            g.drawText (l.text, l.x - 90, l.y - 8, 180, 16, juce::Justification::centred, false);
        }
        paintTitle (g);

        // Top right: which build this is, so a test build can be told from the one before.
        g.setColour (colour::textDim);
        g.setFont (panelFont (10.5f, false));
        g.drawText (omega::EditorBase::versionText(), referenceWidth - cheek - 420, 3, 410, 14, juce::Justification::centredRight, false);
    }

private:
    static constexpr int cheek = 22;

    void text (juce::Graphics& g, const juce::String& t, int x, int y, float size, bool bold = true) const
    {
        g.setFont (panelFont (size, bold));
        g.drawText (t, x - 70, y - 8, 140, 16, juce::Justification::centred, false);
    }

    void paintPanel (juce::Graphics& g) const
    {
        const juce::Rectangle<float> body ((float) cheek, 0.0f, (float) (referenceWidth - 2 * cheek), 640.0f);
        g.setGradientFill (juce::ColourGradient (colour::panelTop, 0.0f, 0.0f, colour::panelBottom, 0.0f, 640.0f, false));
        g.fillRect (body);
        g.setColour (juce::Colours::white.withAlpha (0.06f));
        g.drawRect (body, 1.0f);
    }

    void paintWood (juce::Graphics& g) const
    {
        juce::Random grain (7);
        for (const int x : { 0, referenceWidth - cheek })
        {
            const juce::Rectangle<float> r ((float) x, 0.0f, (float) cheek, 640.0f);
            g.setGradientFill (juce::ColourGradient (colour::woodLight, r.getX(), 0.0f, colour::woodDark, r.getRight(), 0.0f, false));
            g.fillRect (r);
            for (int i = 0; i < 16; ++i)
            {
                g.setColour (juce::Colours::black.withAlpha (0.10f + grain.nextFloat() * 0.12f));
                const float gx = r.getX() + 1.0f + grain.nextFloat() * (r.getWidth() - 2.0f);
                g.drawLine (gx, 0.0f, gx + (grain.nextFloat() - 0.5f) * 4.0f, 640.0f, 0.6f + grain.nextFloat());
            }
        }
    }

    void paintScrews (juce::Graphics& g) const
    {
        for (const auto p : { juce::Point<int> (99, 34), { 523, 36 }, { 972, 36 }, { 1398, 34 },
                              { 99, 607 }, { 527, 607 }, { 972, 606 }, { 1398, 606 } })
        {
            g.setColour (juce::Colour (0xff050506));
            g.fillEllipse ((float) p.x - 10.0f, (float) p.y - 10.0f, 20.0f, 20.0f);
            g.setColour (juce::Colour (0xff3a3b3f));
            g.drawEllipse ((float) p.x - 10.0f, (float) p.y - 10.0f, 20.0f, 20.0f, 1.2f);
            g.setColour (juce::Colour (0xff1c1c1e));
            g.drawLine ((float) p.x - 5.0f, (float) p.y, (float) p.x + 5.0f, (float) p.y, 2.2f);
            g.drawLine ((float) p.x, (float) p.y - 5.0f, (float) p.x, (float) p.y + 5.0f, 2.2f);
        }
    }

    // The thin line from each EG amount knob out to its sequencer amount knob, ending in an arrow.
    void paintLines (juce::Graphics& g) const
    {
        g.setColour (colour::text);
        const struct { int y, from, to; } runs[] = { { 132, 196, 320 }, { 310, 196, 320 }, { 132, 650, 765 }, { 310, 650, 765 } };
        for (const auto& r : runs)
        {
            g.drawLine ((float) r.from, (float) r.y, (float) r.to, (float) r.y, 1.2f);
            g.drawLine ((float) r.from, (float) r.y, (float) r.from + 6.0f, (float) r.y - 3.5f, 1.2f);
            g.drawLine ((float) r.from, (float) r.y, (float) r.from + 6.0f, (float) r.y + 3.5f, 1.2f);
        }

        // ORDER bracket.
        g.drawLine (756.0f, 197.0f, 764.0f, 197.0f, 1.2f);
        g.drawLine (764.0f, 197.0f, 764.0f, 243.0f, 1.2f);
        g.drawLine (764.0f, 243.0f, 756.0f, 243.0f, 1.2f);
        g.drawLine (764.0f, 220.0f, 771.0f, 220.0f, 1.2f);

        // The little waveform marks beside the oscillator names and under the folder knob.
        juce::Path sine, triangle, foldTriangle, foldSpikes;
        sine.startNewSubPath (190.0f, 61.0f);
        for (int i = 0; i <= 16; ++i)
            sine.lineTo (190.0f + (float) i, 61.0f - 5.0f * std::sin ((float) i / 16.0f * juce::MathConstants<float>::twoPi));
        triangle.startNewSubPath (226.0f, 244.0f);
        triangle.lineTo (232.0f, 233.0f);
        triangle.lineTo (238.0f, 244.0f);
        foldTriangle.startNewSubPath (535.0f, 197.0f);
        foldTriangle.lineTo (541.0f, 187.0f);
        foldTriangle.lineTo (547.0f, 197.0f);
        foldSpikes.startNewSubPath (606.0f, 197.0f);
        for (int i = 1; i <= 4; ++i)
            foldSpikes.lineTo (606.0f + 4.0f * (float) i, i % 2 ? 187.0f : 197.0f);
        for (const auto* path : { &sine, &triangle, &foldTriangle, &foldSpikes })
            g.strokePath (*path, juce::PathStrokeType (1.5f));
    }

    void paintLegends (juce::Graphics& g) const
    {
        g.setColour (colour::text);
        const struct { const char* t; int x, y; } legends[] =
        {
            { "20Hz", 70, 195 }, { "5kHz", 180, 195 }, { "LO", 75, 373 }, { "1.3kHz", 182, 373 },
            { "(-)", 213, 155 }, { "(+)", 264, 155 }, { "QTZ", 343, 153 },
            { "(-)", 213, 333 }, { "(+)", 264, 333 }, { "QTZ", 343, 331 },
            { "(-)", 663, 155 }, { "(+)", 713, 155 }, { "(-)", 663, 333 }, { "(+)", 713, 333 },
            { "20Hz", 536, 373 }, { "20kHz", 626, 373 },
            { "(-)", 845, 194 }, { "(+)", 915, 194 }, { "VCW", 967, 194 }, { "VCF", 1045, 194 },
            { "LP", 967, 372 }, { "BP", 1045, 372 }, { "SEQ1", 968, 552 }, { "SEQ2", 1045, 552 },
            { "(HOLD TO SAVE)", 318, 398 }, { "<-  (QTZ SCALE)  ->", 432, 398 },
        };
        for (const auto& l : legends)
            text (g, l.t, l.x, l.y, 9.5f, false);

        text (g, "ORDER", 730, 172, 11.0f);
        text (g, "VCW > VCF", 730, 187, 9.5f);
        text (g, "VCF > VCW", 730, 256, 9.5f);
        text (g, "PARALLEL", 800, 220, 9.5f);
        text (g, "BITS", 716, 404, 12.5f);
        text (g, "SEQ1", 592, 440, 10.0f);
        text (g, "SEQ2", 592, 538, 10.0f);

        const float firstStep = 618.0f;
        for (int i = 0; i < 8; ++i)
            text (g, juce::String (i + 1), (int) (firstStep + StepRowPitch * (float) i), 489, 10.0f, false);
    }

    static constexpr float StepRowPitch = 28.4f;

    void paintPatchBayPrinting (juce::Graphics& g) const
    {
        g.setColour (colour::text);
        text (g, "IN /", 1304, 46, 12.0f);
        g.fillRect (1331, 38, 38, 16);
        g.setColour (juce::Colours::black);
        text (g, "OUT", 1350, 46, 12.0f);

        // The MIDI input: the host's MIDI, so it is drawn as a jack but is not a cable target.
        g.setColour (colour::text);
        text (g, "MIDI", 1225, 508, 10.0f);
        const juce::Point<float> c (1225.0f, 539.0f);
        juce::Path hex;
        hex.addPolygon (c, 6, 15.0f, juce::MathConstants<float>::pi / 6.0f);
        g.setGradientFill (juce::ColourGradient (colour::jackNut, c.x - 15.0f, c.y - 15.0f, colour::jackNutDark, c.x + 15.0f, c.y + 15.0f, false));
        g.fillPath (hex);
        g.setColour (colour::jackHole);
        g.fillEllipse (c.x - 7.5f, c.y - 7.5f, 15.0f, 15.0f);
        g.setColour (colour::textDim.withAlpha (0.8f));
        text (g, "host", 1225, 563, 8.5f, false);
    }

    void paintTitle (juce::Graphics& g) const
    {
        g.setColour (colour::text);
        g.setFont (panelFont (24.0f));
        g.drawText ("OMEGA LABYRINTH", 165, 584, 260, 28, juce::Justification::centredLeft, false);
        g.drawLine (430.0f, 586.0f, 430.0f, 610.0f, 1.4f);
        g.setFont (panelFont (11.0f));
        g.drawText ("PARALLEL GENERATIVE", 442, 584, 200, 14, juce::Justification::centredLeft, false);
        g.drawText ("ANALOG SYNTHESIZER", 442, 598, 200, 14, juce::Justification::centredLeft, false);

        // The maker's mark: plain lowercase, not the original maker's logo.
        g.setFont (juce::Font (juce::FontOptions ("Segoe UI", 40.0f, juce::Font::plain)));
        g.drawText ("omega", 650, 576, 200, 46, juce::Justification::centred, false);
    }
};

LabyrinthEditor::LabyrinthEditor (LabyrinthProcessor& p)
    : EditorBase (p), processor (p), content (std::make_unique<Content>())
{
    setLookAndFeel (&lookAndFeel);

    content->setSize (referenceWidth, referenceHeight);
    addAndMakeVisible (*content);

    // Oscillators and mixer.
    addKnob (vcoFreq, "VCO FREQUENCY", 118, 130, 110, 120, 61);
    addKnob (vcoEg1Amt, "EG1 AMT", 238, 132, 40, 238, 96);
    addKnob (vcoSeq1Amt, "SEQ1 AMT", 320, 132, 40, 320, 96);
    addKnob (modVcoFmAmt, "MOD > VCO FM AMT", 277, 220, 40, 278, 186);
    addKnob (vcoLvl, "VCO LVL", 404, 108, 40, 404, 75);
    addKnob (noiseLvl, "NOISE LVL", 466, 165, 40, 466, 131);
    addKnob (ringModLvl, "RING MOD LVL", 403, 220, 40, 403, 186);
    addKnob (noiseTone, "NOISE TONE", 466, 277, 40, 466, 244);
    addKnob (modVcoLvl, "MOD VCO LVL", 404, 333, 40, 404, 301);
    addKnob (modVcoFreq, "MOD VCO FREQUENCY", 118, 310, 110, 138, 239);
    addKnob (modVcoEg1Amt, "EG1 AMT", 238, 310, 40, 238, 275);
    addKnob (modVcoSeq2Amt, "SEQ2 AMT", 320, 310, 40, 320, 275);

    // Wavefolder and filter.
    addKnob (vcwFold, "VCW FOLD", 576, 131, 110, 577, 61);
    addKnob (vcwEg1Amt, "EG1 / CV AMT", 689, 132, 40, 689, 96);
    addKnob (vcwSeq1Amt, "SEQ1 AMT", 765, 132, 40, 765, 96);
    addKnob (vcfCutoff, "VCF CUTOFF", 576, 310, 110, 577, 239);
    addKnob (vcfEg1Amt, "EG1 / CV AMT", 689, 310, 40, 689, 275);
    addKnob (vcfSeq2Amt, "SEQ2 AMT", 765, 311, 40, 765, 275);

    // Output.
    addKnob (vcwBias, "VCW BIAS", 881, 130, 104, 881, 61);
    addKnob (blend, "BLEND", 1013, 130, 104, 1013, 61);
    addKnob (volume, "VOLUME", 1142, 130, 104, 1142, 61);
    addKnob (resonance, "RESONANCE", 881, 310, 104, 881, 239);
    addKnob (filterMode, "FILTER MODE", 1013, 310, 104, 1013, 239);
    addKnob (uMix1Lvl, "U MIX 1 LVL", 1142, 310, 104, 1142, 239);

    // Range, trigger mix and decays.
    addKnob (seq1CvRange, "SEQ1 CV RANGE", 879, 440, 40, 879, 404);
    addKnob (seq2CvRange, "SEQ2 CV RANGE", 879, 538, 40, 879, 500);
    addKnob (egTrigMix, "EG TRIG MIX", 1011, 492, 104, 1011, 415);
    addKnob (eg1Decay, "EG1 DECAY", 1133, 440, 40, 1133, 404);
    addKnob (eg2Decay, "EG2 (VCA) DECAY", 1133, 537, 40, 1133, 500);

    // Sequencer controls.
    addKnob (tempo, "TEMPO", 217, 491, 100, 225, 417);
    addKnob (corrupt1, "CORRUPT", 553, 440, 40, 553, 404);
    addKnob (corrupt2, "CORRUPT", 553, 538, 40, 553, 500);
    addHold ("trigger", "TRIGGER", 126, 440, LedButton::Look::pad, colour::padGrey, 44);
    {
        auto& run = addLed ("RUN / STOP", 126, 537, LedButton::Look::pad, colour::padRed, 44, 70);
        run.setHint ("RUN / STOP: start or stop both sequencers", &status);
        run.onDown = [this] (bool) { setChoice ("run", choiceOf ("run") == 0 ? 1 : 0); };
        runPad = &run; // its light follows what the engine is doing, which MIDI stop can change
    }

    const int col[] = { 318, 374, 430, 485 };
    const int row[] = { 440, 488, 538 };
    addBufferButton (col[0], row[0]);
    addPress ("length1", "LENGTH", col[1], row[0], LedButton::Look::coloured, colour::buttonCyan);
    addPress ("bitShift1", "BIT SHIFT", col[2], row[0], LedButton::Look::coloured, colour::buttonOrange);
    addHold ("bitFlip1", "BIT FLIP", col[3], row[0], LedButton::Look::coloured, colour::buttonTeal, 20);
    addPress ("reset", "RESET", col[0], row[1], LedButton::Look::black, colour::accent);
    addToggle ("chain", "CHAIN SEQ", col[1], row[1]);
    addPress ("clearSeq", "CLEAR", col[3], row[1], LedButton::Look::black, colour::accent);
    addPress ("advance", "ADVANCE", col[0], row[2], LedButton::Look::black, colour::accent);
    addPress ("length2", "LENGTH", col[1], row[2], LedButton::Look::coloured, colour::buttonCyan);
    addPress ("bitShift2", "BIT SHIFT", col[2], row[2], LedButton::Look::coloured, colour::buttonOrange);
    addHold ("bitFlip2", "BIT FLIP", col[3], row[2], LedButton::Look::coloured, colour::buttonTeal, 20);

    addScaleAndHostButtons();
    addOrderSwitch();
    addSequencerRows();
    addPatchBay();

    status.setBounds (12, 642, referenceWidth - 24, size::statusHeight);
    content->addAndMakeVisible (status);

    setResizable (true, false);
    getConstrainer()->setFixedAspectRatio ((double) referenceWidth / (double) referenceHeight);
    setResizeLimits (referenceWidth / 2, referenceHeight / 2, referenceWidth * 2, referenceHeight * 2);
    setSize (referenceWidth * 4 / 5, referenceHeight * 4 / 5);

    // The preset selector, top centre between the screws.
    presetBar = std::make_unique<PresetBar> (processor.getPresets(), status);
    presetBar->setBounds (600, 7, 340, 26);
    content->addAndMakeVisible (*presetBar);

    midiLight = std::make_unique<IndicatorLight> (colour::playHead);
    midiLight->setBounds (1186, 505, 12, 12);
    content->addAndMakeVisible (*midiLight);

    checkNothingOverlaps();
    startTimerHz (20);
}

LabyrinthEditor::~LabyrinthEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void LabyrinthEditor::timerCallback()
{
    runPad->setLit (processor.isRunning());
    midiLight->setLit (processor.isMidiClockActive());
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

void LabyrinthEditor::addKnob (int knob, const juce::String& label, int x, int y, int diameter, int labelX, int labelY)
{
    auto k = std::make_unique<PanelKnob> (processor.getState(), knobSpecs[(size_t) knob].id, status);
    k->setBounds (PanelKnob::boundsFor ({ x, y }, diameter));
    content->addAndMakeVisible (*k);
    knobs.push_back (std::move (k));
    content->labels.push_back ({ label, labelX, labelY, diameter >= 100 ? 14.0f : 11.5f });
}

LedButton& LabyrinthEditor::addLed (const juce::String& label, int x, int y, LedButton::Look look, juce::Colour colour,
                                    int diameter, int width)
{
    auto b = std::make_unique<LedButton> (label, colour, look, diameter);
    b->setBounds (x - width / 2, y - LedButton::labelSpace - diameter / 2 - 1, width,
                  LedButton::labelSpace + diameter + 2 + LedButton::readoutSpace);
    b->setHint (label, &status);
    content->addAndMakeVisible (*b);
    leds.push_back (std::move (b));
    return *leds.back();
}

void LabyrinthEditor::addToggle (const juce::String& id, const juce::String& label, int x, int y, int width)
{
    auto& b = addLed (label, x, y, LedButton::Look::black, colour::accent, 20, width);
    b.setHint (parameter (id)->getName (60) + ": click to switch", &status);
    b.onDown = [this, id] (bool) { setChoice (id, choiceOf (id) == 0 ? 1 : 0); };
    watch (id, [&b] (float v) { b.setLit (v > 0.5f); });
}

void LabyrinthEditor::addHold (const juce::String& id, const juce::String& label, int x, int y, LedButton::Look look,
                               juce::Colour colour, int diameter)
{
    auto& b = addLed (label, x, y, look, colour, diameter, look == LedButton::Look::pad ? 70 : 54);
    b.setHint (label + ": held while pressed", &status);
    auto* p = parameter (id);
    b.onDown = [p] (bool) { p->beginChangeGesture(); p->setValueNotifyingHost (1.0f); };
    b.onUp = [p] { p->setValueNotifyingHost (0.0f); p->endChangeGesture(); };
    watch (id, [&b] (float v) { b.setLit (v > 0.5f); });
}

void LabyrinthEditor::addPress (const juce::String& id, const juce::String& label, int x, int y, LedButton::Look look,
                                juce::Colour colour)
{
    pulses.push_back (std::make_unique<ButtonPulse> (processor.getState(), id));
    auto* pulse = pulses.back().get();
    auto& b = addLed (label, x, y, look, colour);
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

    auto& b = addLed ("BUFFER", x, y, LedButton::Look::black, colour::accent);
    b.setHint ("BUFFER: tap to recall the saved pattern, hold to save the current one", &status);
    b.onDown = [hold] (bool) { hold->pressed(); };
    b.onUp = [hold] { hold->released(); };
    keepAlive.push_back (hold);
}

void LabyrinthEditor::addOrderSwitch()
{
    // Top to bottom as printed: VCW then VCF, parallel, VCF then VCW. Positions map to the Order choices.
    static constexpr int choiceAt[] = { 1, 0, 2 };

    auto sw = std::make_unique<ThreeWaySwitch> (status);
    // The target covers the printed position names as well as the switch itself (centred on 730, 220).
    sw->setBounds (632, 178, 196, 84);
    sw->setHint ("click a position name, or drag or scroll: VCW into VCF (top), parallel (middle), VCF into VCW (bottom)");
    if (auto* p = parameter ("order"))
        sw->setDescription ([p] { return p->getName (64).toUpperCase() + ":  " + p->getCurrentValueAsText(); });
    sw->onChange = [this] (int position) { setChoice ("order", choiceAt[position]); };
    auto* raw = sw.get();
    watch ("order", [raw] (float v)
    {
        for (int position = 0; position < 3; ++position)
            if (choiceAt[position] == (int) std::lround (v))
                raw->setPosition (position);
    });
    content->addAndMakeVisible (*sw);
    switches.push_back (std::move (sw));
}

void LabyrinthEditor::addScaleAndHostButtons()
{
    // Quantiser scale: one grey light that steps through the sixteen scales, the name printed under it.
    {
        auto& b = addLed ("", 430, 488, LedButton::Look::coloured, juce::Colour (0xff9a9a9a));
        b.setHint ("SCALE: click or scroll for the next scale, right-click or shift-click for the previous", &status);
        const int count = (int) parameter ("scale")->getNumSteps();
        const auto step = [this, count] (int direction) { setChoice ("scale", (choiceOf ("scale") + direction + count) % count); };
        b.onDown = [step] (bool secondary) { step (secondary ? -1 : 1); };
        b.onWheel = step;
        watch ("scale", [this, &b] (float) { b.setReadout (parameter ("scale")->getCurrentValueAsText()); });
    }

    // Setup switches, along the foot of the panel.
    {
        auto& sync = addLed ("HOST SYNC", 1035, 604, LedButton::Look::black, colour::accent, 20, 72);
        sync.setHint ("HOST SYNC: step the sequencers from the host's tempo and position instead of TEMPO", &status);
        sync.onDown = [this] (bool) { setChoice ("hostSync", choiceOf ("hostSync") == 0 ? 1 : 0); };
        watch ("hostSync", [&sync] (float v) { sync.setLit (v > 0.5f); });

        auto& steps = addLed ("STEPS / BEAT", 1110, 604, LedButton::Look::black, colour::accent, 20, 72);
        steps.setHint ("STEPS / BEAT: how many sequencer steps fit in a beat when synced to the host", &status);
        const auto cycle = [this] (int direction) { setChoice ("hostSteps", (choiceOf ("hostSteps") + direction + hostStepCount) % hostStepCount); };
        steps.onDown = [cycle] (bool secondary) { cycle (secondary ? -1 : 1); };
        steps.onWheel = cycle;
        watch ("hostSteps", [this, &steps] (float) { steps.setReadout (parameter ("hostSteps")->getCurrentValueAsText()); steps.setLit (true); });

        auto& uni = addLed ("CV 0 TO +5", 1185, 604, LedButton::Look::black, colour::accent, 20, 72);
        uni.setHint ("CV 0 TO +5: sequencer CV outputs 0 to +5 V instead of -5 to +5 V", &status);
        uni.onDown = [this] (bool) { setChoice ("unipolar", choiceOf ("unipolar") == 0 ? 1 : 0); };
        watch ("unipolar", [&uni] (float v) { uni.setLit (v > 0.5f); });

        auto& recall = addLed ("RESET RECALLS", 1260, 604, LedButton::Look::black, colour::accent, 20, 72);
        recall.setHint ("RESET RECALLS: a pulse in the RESET jack also recalls the saved BUFFER pattern", &status);
        recall.onDown = [this] (bool) { setChoice ("resetRecalls", choiceOf ("resetRecalls") == 0 ? 1 : 0); };
        watch ("resetRecalls", [&recall] (float v) { recall.setLit (v > 0.5f); });

        auto& drift = addLed ("DRIFT", 1335, 604, LedButton::Look::black, colour::accent, 20, 72);
        drift.setHint ("DRIFT: the two oscillators' tuning wanders a few cents, as analogue oscillators do", &status);
        drift.onDown = [this] (bool) { setChoice ("drift", choiceOf ("drift") == 0 ? 1 : 0); };
        watch ("drift", [&drift] (float v) { drift.setLit (v > 0.5f); });
    }
}

void LabyrinthEditor::addSequencerRows()
{
    for (int bank = 0; bank < 2; ++bank)
    {
        rows.push_back (std::make_unique<StepRow> ([this, bank] { return processor.bankView (bank); }));
        const int r = StepRow::ledRadius + 2;
        rows.back()->setBounds (618 - r, (bank == 0 ? 440 : 538) - r, 2 * r + (int) (7.0f * StepRow::pitch) + 1, 2 * r + 12);
        content->addAndMakeVisible (*rows.back());
    }
}

void LabyrinthEditor::addPatchBay()
{
    patchPanel = std::make_unique<PatchPanel> (processor.getState(), LabyrinthEngine::makePatchBay(), "cable.", status);
    patchPanel->setBounds (0, 0, referenceWidth, referenceHeight);

    const auto layout = LabyrinthEngine::makePatchBay();
    const int columnX[] = { 1225, 1288, 1351, 1414 };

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
            const juce::Point<int> centre { columnX[col], 104 + (int) std::lround (62.1 * row) };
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
    for (const auto& w : switches) boxes.push_back (w->getBounds());
    for (size_t i = 0; i < boxes.size(); ++i)
        for (size_t j = i + 1; j < boxes.size(); ++j)
            jassert (! boxes[i].intersects (boxes[j]));
#endif
}
} // namespace omega::labyrinth
