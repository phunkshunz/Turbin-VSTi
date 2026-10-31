#pragma once

#include "PluginProcessor.h"
#include "Gui.h"
#include "About.h"

class TurbinContent;

class TurbinEditor : public juce::AudioProcessorEditor
{
public:
    explicit TurbinEditor (TurbinProcessor&);
    ~TurbinEditor() override;
    void resized() override;
    static constexpr int kW = 1100, kH = 720;
    TurbinProcessor& proc;

private:
    ArmLnF lnf;
    void byggPanel();
    std::unique_ptr<TurbinContent> content;
    sprak::Knapp sprakKnapp;
    juce::TooltipWindow tips { this, 600 };
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TurbinEditor)
};
