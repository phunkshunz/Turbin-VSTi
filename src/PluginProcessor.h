#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "Presets.h"

// DEMO: byggs med -DTURBIN_DEMO=ON. Samma kod, men bara makrona öppna.
#ifndef TURBIN_DEMO
 #define TURBIN_DEMO 0
#endif

class TurbinProcessor : public juce::AudioProcessor, private juce::Timer
{
public:
    TurbinProcessor();
    ~TurbinProcessor() override { stopTimer(); }

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    static constexpr bool isDemo = TURBIN_DEMO != 0;
    const juce::String getName() const override { return isDemo ? "TURBIN DEMO" : "TURBIN"; }
    // Demons ljud: de två första i varje kategori (index i presets())
    static const std::vector<int>& demoPresets();
    static bool presetAllowed (int index);
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return std::numeric_limits<double>::infinity(); } // aldrig sövas av DAW:en (Bitwig)
    int getNumPrograms() override { return (int) tb::presets().size(); }
    int getCurrentProgram() override { return std::max (0, currentPreset.load()); }
    void setCurrentProgram (int i) override { applyPreset (i); }
    const juce::String getProgramName (int i) override { return i >= 0 && i < getNumPrograms() ? tb::presets()[(size_t) i].name : juce::String(); }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    void setParam (const juce::String& id, float realValue);
    void applyPreset (int index);
    void spin (float amount);                   // SNURRA: slumpa fram ett nytt ljud ur ett befintligt
    // Tärningar: "a", "b", "nav", "brus", "driv", "f1", "f2", "amp", "e2", "e3", "lfo1", "lfo2", "steg", "sladdar", "chorus", "delay", "reverb" eller "allt"
    void randomise (const juce::String& section);
    bool undo();
    bool canUndo() const { return ! undoStack.empty(); }
    bool saveUserPreset (const juce::String& name);
    bool loadUserPreset (const juce::File& f);
    static juce::File userPresetFolder();
    juce::Array<juce::File> userPresets() const;

    juce::String macroName (int m) const { const juce::ScopedLock sl (nameLock); return macroNames[m]; }
    juce::String patchName() const { const juce::ScopedLock sl (nameLock); return currentName; }

    juce::AudioProcessorValueTreeState apvts;
    tb::Synth synth;
    tb::Varvtal varvtal;
    tb::Ackord ackord;
    std::atomic<float> varvNow { 0.0f };
    static bool keepOnPreset (const juce::String& id) { return id == "varv" || id == "trog" || id.startsWith ("ack") || id.startsWith ("hall") || id.startsWith ("nod") || id == "overvarv" || id.startsWith ("xy"); }
    std::atomic<int> currentPreset { 0 };
    std::atomic<int> nameVersion { 0 };

private:
    void timerCallback() override;
    std::vector<std::pair<juce::String, float>> demoLocked; // allt utom makrona och master, låst till ljudet
    void pushUndo();
    std::vector<juce::ValueTree> undoStack;
    void setNames (const juce::String& name, const juce::String* macros);
    void resetAll();

    tb::ParamCache cache;
    tb::Params params;
    tb::AckordParams ackParams;
    juce::MidiBuffer chordMidi;
    std::atomic<float>* pv[8] {};
    std::atomic<float>* ph[6] {};
    std::atomic<float>* px[4] {};   // xy_x, xy_y, xy_djup, xy_fro
    tb::XyPlatta xy;   // hallen, hall_tid, hall_ljus, nodstopp, overvarv, nod_tid
    tb::Hallen hallen;
    tb::Nodstopp nodstopp;
    tb::Overvarv overvarv;
    std::array<bool, 128> heldNote {};
    std::vector<int> chordNow;
    bool chordDirty = false;
public:
    std::atomic<int> nodState { 0 };   // för panelen
private:
    int maxBlock = 512;
    juce::CriticalSection nameLock;
    juce::String macroNames[tb::kMacros];
    juce::String currentName;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TurbinProcessor)
};
