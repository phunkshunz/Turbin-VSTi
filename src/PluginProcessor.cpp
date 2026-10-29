#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace tb;

TurbinProcessor::TurbinProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "TURBIN", createLayout())
{
    cache.init (apvts);
    applyPreset (1);   // första basen, så att det låter direkt
}

bool TurbinProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

void TurbinProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    maxBlock = std::max (64, samplesPerBlock);
    synth.prepare (sampleRate, maxBlock);
    setLatencySamples (Synth::latency());
}

void TurbinProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    buffer.clear();
    if (n == 0) return;
    cache.read (params);
    double bpm = 124.0, ppq = 0.0;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            if (auto b = pos->getBpm()) bpm = *b;
            if (auto q = pos->getPpqPosition()) ppq = *q;
        }
    bpm = juce::jlimit (30.0, 300.0, bpm);
    const double beatsPerSample = bpm / 60.0 / getSampleRate();

    // rendera mellan MIDI-händelserna (sampelexakt), i bitar som får plats
    auto render = [&] (int from, int to)
    {
        while (from < to)
        {
            const int m = std::min (maxBlock, to - from);
            synth.process (params, bpm, ppq + from * beatsPerSample, buffer, from, m);
            from += m;
        }
    };
    int pos = 0;
    for (const auto meta : midi)
    {
        const int at = juce::jlimit (0, n, meta.samplePosition);
        render (pos, at);
        pos = at;
        const auto m = meta.getMessage();
        if (m.isNoteOn()) synth.noteOn (params, m.getNoteNumber(), m.getFloatVelocity());
        else if (m.isNoteOff()) synth.noteOff (params, m.getNoteNumber());
        else if (m.isPitchWheel()) synth.bend = (float) (m.getPitchWheelValue() - 8192) / 8192.0f;
        else if (m.isController() && m.getControllerNumber() == 1) synth.modWheel = (float) m.getControllerValue() / 127.0f;
        else if (m.isController() && m.getControllerNumber() == 64) synth.sustain (m.getControllerValue() >= 64);
        else if (m.isChannelPressure()) synth.pressure = (float) m.getChannelPressureValue() / 127.0f;
        else if (m.isAftertouch()) synth.pressure = (float) m.getAfterTouchValue() / 127.0f;
        else if (m.isAllNotesOff() || m.isAllSoundOff()) synth.allOff();
    }
    render (pos, n);
    if (buffer.getNumChannels() == 1)
        buffer.applyGain (0.7f);
}

// ------------------------------------------------------------ presets
void TurbinProcessor::setParam (const juce::String& id, float realValue)
{
    if (auto* p = apvts.getParameter (id))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 (realValue));
        p->endChangeGesture();
    }
}

void TurbinProcessor::resetAll()
{
    for (auto* prm : getParameters())
        if (auto* a = dynamic_cast<juce::RangedAudioParameter*> (prm))
        { a->beginChangeGesture(); a->setValueNotifyingHost (a->getDefaultValue()); a->endChangeGesture(); }
}

void TurbinProcessor::setNames (const juce::String& name, const juce::String* macros)
{
    {
        const juce::ScopedLock sl (nameLock);
        currentName = name;
        for (int m = 0; m < kMacros; ++m) macroNames[m] = macros != nullptr && macros[m].isNotEmpty() ? macros[m] : "MAKRO " + juce::String (m + 1);
    }
    ++nameVersion;
}

void TurbinProcessor::applyPreset (int index)
{
    const auto& all = presets();
    if (index < 0 || index >= (int) all.size()) return;
    const auto& pr = all[(size_t) index];
    resetAll();
    for (const auto& [id, v] : pr.values) setParam (id, v);
    currentPreset.store (index);
    setNames (pr.name, pr.macroNames);
}

void TurbinProcessor::spin (float amount)
{
    // Snurra turbinen: utgå från ett slumpat fabriksljud och vrid på det som
    // ändrar karaktären, inom gränser som alltid låter bra.
    juce::Random r;
    const auto& all = presets();
    const int base = 1 + r.nextInt ((int) all.size() - 1);
    applyPreset (base);
    auto wiggle = [&] (const juce::String& id, float range)
    {
        if (auto* p = apvts.getParameter (id))
        {
            const float v = juce::jlimit (0.0f, 1.0f, p->getValue() + (r.nextFloat() * 2.0f - 1.0f) * range * amount);
            p->beginChangeGesture(); p->setValueNotifyingHost (v); p->endChangeGesture();
        }
    };
    for (auto* id : { "a_pos", "b_pos", "a_vridm", "b_vridm", "nav_a", "b_till_a", "f1_res", "driv", "e2_d", "ch_mix", "dl_mix", "rv_mix" }) wiggle (id, 0.35f);
    for (auto* id : { "f1_frek", "f1_env", "a_det" }) wiggle (id, 0.15f);
    if (r.nextFloat() < 0.4f * amount) setParam ("a_tab", (float) r.nextInt (kNumTables));
    if (r.nextFloat() < 0.4f * amount) setParam ("b_tab", (float) r.nextInt (kNumTables));
    if (r.nextFloat() < 0.25f * amount) setParam ("a_vrid", (float) r.nextInt (kNumWarps));
    juce::String macros[kMacros];
    for (int m = 0; m < kMacros; ++m) macros[m] = macroName (m);
    setNames (patchName() + juce::String::fromUTF8 (" (snurrad)"), macros);
    currentPreset.store (-1);
}

juce::File TurbinProcessor::userPresetFolder()
{
    auto d = juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Phunkshunz").getChildFile ("TURBIN Presets");
    d.createDirectory();
    return d;
}

juce::Array<juce::File> TurbinProcessor::userPresets() const
{
    auto files = userPresetFolder().findChildFiles (juce::File::findFiles, false, "*.turbin");
    files.sort();
    return files;
}

bool TurbinProcessor::saveUserPreset (const juce::String& name)
{
    auto state = apvts.copyState();
    state.setProperty ("namn", name, nullptr);
    for (int m = 0; m < kMacros; ++m) state.setProperty ("makronamn" + juce::String (m + 1), macroName (m), nullptr);
    auto xml = state.createXml();
    if (xml == nullptr) return false;
    const auto f = userPresetFolder().getChildFile (juce::File::createLegalFileName (name) + ".turbin");
    if (! xml->writeTo (f)) return false;
    juce::String macros[kMacros];
    for (int m = 0; m < kMacros; ++m) macros[m] = macroName (m);
    setNames (name, macros);
    return true;
}

bool TurbinProcessor::loadUserPreset (const juce::File& f)
{
    auto xml = juce::XmlDocument::parse (f);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType())) return false;
    auto t = juce::ValueTree::fromXml (*xml);
    apvts.replaceState (t);
    juce::String macros[kMacros];
    for (int m = 0; m < kMacros; ++m) macros[m] = t.getProperty ("makronamn" + juce::String (m + 1), "").toString();
    setNames (t.getProperty ("namn", f.getFileNameWithoutExtension()).toString(), macros);
    currentPreset.store (-1);
    return true;
}

// ------------------------------------------------------------ läge
void TurbinProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    state.setProperty ("preset", currentPreset.load(), nullptr);
    state.setProperty ("namn", patchName(), nullptr);
    for (int m = 0; m < kMacros; ++m) state.setProperty ("makronamn" + juce::String (m + 1), macroName (m), nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, dest);
}

void TurbinProcessor::setStateInformation (const void* data, int size)
{
    auto xml = getXmlFromBinary (data, size);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType())) return;
    auto t = juce::ValueTree::fromXml (*xml);
    currentPreset.store ((int) t.getProperty ("preset", -1));
    juce::String macros[kMacros];
    for (int m = 0; m < kMacros; ++m) macros[m] = t.getProperty ("makronamn" + juce::String (m + 1), "").toString();
    const juce::String name = t.getProperty ("namn", "").toString();
    apvts.replaceState (t);
    setNames (name, macros);
}

juce::AudioProcessorEditor* TurbinProcessor::createEditor() { return new TurbinEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new TurbinProcessor(); }
