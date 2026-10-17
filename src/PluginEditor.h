#pragma once

#include "PluginProcessor.h"
#include "Gui.h"
#include "About.h"

// VALV: panelen. Till vänster VALVET där ljuden förvaras, till höger rattarna, längst ned ett tangentbord.
class ValvEditor : public juce::AudioProcessorEditor,
                   private juce::Timer,
                   private juce::ListBoxModel
{
public:
    explicit ValvEditor (ValvProcessor&);
    ~ValvEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;

private:
    void timerCallback() override;

    // VALVET: listan med ljud i vald grupp
    int getNumRows() override;
    void paintListBoxItem (int row, juce::Graphics&, int width, int height, bool selected) override;
    void listBoxItemClicked (int row, const juce::MouseEvent&) override;

    void showGroup (const juce::String& g);
    void refreshPresetBox();
    void step (int delta);
    void layoutKnobs (juce::Rectangle<int> area, std::initializer_list<int> params, int cols, int cellH);

    ValvProcessor& proc;
    ValvLnF lnf;

    // överst
    juce::Rectangle<int> logoArea;
    juce::TextButton prevBtn, nextBtn, undoBtn;
    juce::ComboBox presetBox;
    DiceButton bigDice { juce::String::fromUTF8 ("SLUMPA: blandar två ljud ur gruppen till ett nytt") };

    // VALVET
    juce::OwnedArray<juce::TextButton> groupBtns;
    juce::ListBox list;
    juce::String shownGroup;
    juce::Array<int> rows;

    // rattar och väljare
    std::array<std::unique_ptr<Knob>, valv::NumParams> knobs;
    juce::ComboBox fmodeBox, lfoWaveBox, lfoDivBox, modeBox, ekoDivBox;
    juce::TextButton syncBtn;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>> boxAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> syncAtt;

    DiceButton diceOsc, diceFilter, diceEnv, diceLfo, diceFx;

    juce::MidiKeyboardComponent keyboard;
    AboutOverlay about { "VALV", juce::String::fromUTF8 ("Synth med ljudbibliotek") };

    juce::Rectangle<int> topR, vaultR, oscR, filtR, spelR, envR, lfoR, fxR, meterR;
    int lastPreset = -2, lastDice = -1;
    float shownLevel = 0.0f, shownValve = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ValvEditor)
};
