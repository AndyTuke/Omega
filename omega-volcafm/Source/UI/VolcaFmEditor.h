#pragma once

#include <UI/NoteKeyEditor.h>

namespace omega::volcafm
{
class VolcaFmProcessor;

// The Volca FM's panel: two sliders, eleven knobs, a display of nine digits and twenty-seven keys that play or, sixteen of them, are
// the steps. With EDIT lit, PROGRAM picks one of the numbers a sound is made of, for the operator the two arrows choose, and the
// second slider sets it.
class VolcaFmEditor : public omega::ui::NoteKeyEditor
{
public:
    explicit VolcaFmEditor (VolcaFmProcessor&);

private:
    void addKnobs();
    void addButtons();
    void addKeys();
    void addDisplay();

    int noteOfKey (int key) const override;
    void loadOrSave (int key, bool saves) override { loadOrSaveSequence (key, saves, 16); }
    void pressWithFunc (int key) override;
    juce::String funcHint (int key) const override;
    juce::String moveText (int lane, float share) const override;
    juce::String usualWord() const override;
    juce::Colour keyColour (bool isHeld) const override;
    void showOwn() override;
    std::uint32_t functionsOn() const;

    // ---- Programs
    int programNow() const { return choiceOf ("program"); }
    juce::String programName (int index) const;
    void saveProgramTo (int index);
    void randomiseProgram();
    void showProgramMenu();
    void showSaveMenu();
    void showExportMenu();
    void pickFromMenu (int item);
    void loadFile (const juce::File&);
    void saveFile (int whichBank); // -1: the program chosen
    void askName();

    // ---- EDIT
    void toggleEdit();
    void moveItem (int way);
    void moveOperator (int way);
    int valueNow() const;
    void setValue (int value);
    juce::String itemWord() const;
    juce::String itemHint() const;
    bool editing = false;
    int item = 0, op = 0; // op 6: all of them

    VolcaFmProcessor& synth;
    std::array<omega::ui::LedButton*, 11> sharps {};
    omega::ui::LedButton *octaveDown = nullptr, *octaveUp = nullptr, *saveKey = nullptr, *editKey = nullptr;
    omega::ui::PanelKnob *programKnob = nullptr, *velocitySlider = nullptr, *valueSlider = nullptr;
    omega::ui::EndlessKnob* itemKnob = nullptr;
    std::unique_ptr<juce::FileChooser> chooser;
    juce::Random dice;
};
} // namespace omega::volcafm
