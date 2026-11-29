#include "PluginProcessor.h"
#include "Licens.h"
#include "PluginEditor.h"

using namespace tb;

TurbinProcessor::TurbinProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "TURBIN", createLayout())
{
#if TURBIN_TEST_UNLOCKED
    licens::upplast().store (true);
#else
    if (! TurbinProcessor::isDemo) licens::kontrollera(); // fullversionen: finns en giltig nyckel?
#endif
    cache.init (apvts);
    {
        const char* ids[8] = { "varv", "trog", "ack", "ack_rytm", "ack_vandra", "ack_sprid", "ack_liv", "ack_sjalv" };
        for (int i = 0; i < 8; ++i) pv[i] = apvts.getRawParameterValue (ids[i]);
        const char* hid[6] = { "hallen", "hall_tid", "hall_ljus", "nodstopp", "overvarv", "nod_tid" };
        for (int i = 0; i < 6; ++i) ph[i] = apvts.getRawParameterValue (hid[i]);
        const char* xid[4] = { "xy_x", "xy_y", "xy_djup", "xy_fro" };
        for (int i = 0; i < 4; ++i) px[i] = apvts.getRawParameterValue (xid[i]);
    }
    applyPreset (isDemo ? demoPresets().front() : 1);   // första basen, så att det låter direkt
    undoStack.clear();
    if (isDemo) startTimerHz (10);
}

bool TurbinProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

void TurbinProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    maxBlock = std::max (64, samplesPerBlock);
    chordMidi.ensureSize (4096);
    ackord.reset();
    varvtal.now = pv[0] != nullptr ? pv[0]->load() : 0.0f;
    synth.prepare (sampleRate, maxBlock);
    hallen.prepare (sampleRate);
    nodstopp.prepare (sampleRate);
    overvarv.ton = 0; heldNote.fill (false); chordNow.reserve (128);
    setLatencySamples (Synth::latency());
}

void TurbinProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    // Ingen giltig nyckel: tyst tills maskinen låses upp
    if (! TurbinProcessor::isDemo && ! licens::upplast().load (std::memory_order_relaxed)) { buffer.clear(); midi.clear(); return; }
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    buffer.clear();
    if (n == 0) return;
    cache.read (params);
    double bpm = 124.0, ppq = 0.0;
    bool playing = false;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            if (auto b = pos->getBpm()) bpm = *b;
            if (auto q = pos->getPpqPosition()) ppq = *q;
            playing = pos->getIsPlaying();
        }
    bpm = juce::jlimit (30.0, 300.0, bpm);
    const double beatsPerSample = bpm / 60.0 / getSampleRate();

    // VARVTAL: med tröghet, lagt ovanpå ljudet
    // ÖVERVARV: VARVTAL i botten (snabbt) och tonen skriker uppåt så länge knappen hålls
    const bool over = ph[4]->load() > 0.5f;
    const float nodSec = (float) (nodTidBeats ((int) ph[5]->load()) * 60.0 / bpm);
    overvarv.tick (over, nodSec, n, getSampleRate());
    synth.tonOff = overvarv.ton;
    varvtal.tick (over ? 1.0f : pv[0]->load(), over ? 0.05f : pv[1]->load(), n, getSampleRate());
    Varvtal::apply (params, varvtal.now);
    varvNow.store (varvtal.now);

    // XY-PLATTAN: ett drag flyttar alla 8 makron
    xy.apply (params, px[0]->load(), px[1]->load(), px[2]->load(), (int) px[3]->load(), n, getSampleRate());

    // ACKORDMASKINEN: en tangent blir ett ackord
    ackParams.typ = isDemo ? 0 : (int) pv[2]->load();
    ackParams.rytm = (int) pv[3]->load(); ackParams.vandra = (int) pv[4]->load();
    ackParams.sprid = pv[5]->load(); ackParams.liv = pv[6]->load(); ackParams.sjalv = pv[7]->load() > 0.5f;
    ackParams.xyX = px[0]->load(); ackParams.xyY = px[1]->load();
    ackord.process (ackParams, midi, chordMidi, n, ppq, bpm, getSampleRate(), playing);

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
    for (const auto meta : chordMidi)
    {
        const int at = juce::jlimit (0, n, meta.samplePosition);
        render (pos, at);
        pos = at;
        const auto m = meta.getMessage();
        if (m.isNoteOn()) { synth.noteOn (params, m.getNoteNumber(), m.getFloatVelocity()); heldNote[(size_t) m.getNoteNumber()] = true; chordDirty = true; }
        else if (m.isNoteOff()) { synth.noteOff (params, m.getNoteNumber()); heldNote[(size_t) m.getNoteNumber()] = false; }
        else if (m.isPitchWheel()) synth.bend = (float) (m.getPitchWheelValue() - 8192) / 8192.0f;
        else if (m.isController() && m.getControllerNumber() == 1) synth.modWheel = (float) m.getControllerValue() / 127.0f;
        else if (m.isController() && m.getControllerNumber() == 64) synth.sustain (m.getControllerValue() >= 64);
        else if (m.isChannelPressure()) synth.pressure = (float) m.getChannelPressureValue() / 127.0f;
        else if (m.isAftertouch()) synth.pressure = (float) m.getAfterTouchValue() / 127.0f;
        else if (m.isAllNotesOff() || m.isAllSoundOff()) { synth.allOff(); heldNote.fill (false); }
    }
    render (pos, n);

    // HALLEN: stäms efter tonerna som spelas (nya toner byter ackord, släppta behåller det)
    if (chordDirty)
    {
        chordDirty = false;
        chordNow.clear();
        for (int k = 0; k < 128 && chordNow.size() < 6; ++k) if (heldNote[(size_t) k]) chordNow.push_back (k);
        hallen.setNotes (chordNow);
    }
    if (buffer.getNumChannels() >= 2)
    {
        auto* L = buffer.getWritePointer (0); auto* R = buffer.getWritePointer (1);
        hallen.process (L, R, n, ph[0]->load(), ph[1]->load(), ph[2]->load());
        nodstopp.process (L, R, n, ph[3]->load() > 0.5f, nodSec);
    }
    nodState.store ((int) nodstopp.now() != 0 ? 1 : (over ? 2 : 0), std::memory_order_relaxed);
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
        if (! keepOnPreset (a->paramID))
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

const std::vector<int>& TurbinProcessor::demoPresets()
{
    static const std::vector<int> v = []
    {
        std::vector<int> out;
        const auto& all = tb::presets();
        for (const auto& cat : tb::presetCategories())
        {
            int n = 0;
            for (int i = 0; i < (int) all.size() && n < 2; ++i)
                if (all[(size_t) i].category == cat) { out.push_back (i); ++n; }
        }
        if (out.empty()) out.push_back (0);
        return out;
    }();
    return v;
}

bool TurbinProcessor::presetAllowed (int index)
{
    if (! isDemo) return true;
    const auto& d = demoPresets();
    return std::find (d.begin(), d.end(), index) != d.end();
}

// Demo: allt utom makrona och master går tillbaka till ljudet (även automation från DAW:en)
void TurbinProcessor::timerCallback()
{
    for (const auto& [id, v] : demoLocked)
        if (auto* raw = apvts.getRawParameterValue (id); raw != nullptr && std::abs (raw->load() - v) > 1.0e-4f)
            setParam (id, v);
}

void TurbinProcessor::applyPreset (int index)
{
    const auto& all = presets();
    if (index < 0 || index >= (int) all.size() || ! presetAllowed (index)) return;
    const auto& pr = all[(size_t) index];
    pushUndo();
    resetAll();
    for (const auto& [id, v] : pr.values) setParam (id, v);
    currentPreset.store (index);
    setNames (pr.name, pr.macroNames);
    if (isDemo)
    {
        demoLocked.clear();
        for (auto* prm : getParameters())
            if (auto* a = dynamic_cast<juce::RangedAudioParameter*> (prm))
                if (! a->paramID.startsWith ("makro") && a->paramID != "master" && a->paramID != "varv" && a->paramID != "trog")
                    demoLocked.push_back ({ a->paramID, apvts.getRawParameterValue (a->paramID)->load() });
    }
}

void TurbinProcessor::spin (float amount)
{
    if (isDemo) return;
    // Snurra turbinen: utgå från ett slumpat fabriksljud och vrid på det som
    // ändrar karaktären, inom gränser som alltid låter bra.
    pushUndo();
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

// ------------------------------------------------------------ tärningar och ångra
void TurbinProcessor::pushUndo()
{
    undoStack.push_back (apvts.copyState());
    if (undoStack.size() > 24) undoStack.erase (undoStack.begin());
}

bool TurbinProcessor::undo()
{
    if (isDemo) return false;
    if (undoStack.empty()) return false;
    apvts.replaceState (undoStack.back());
    undoStack.pop_back();
    currentPreset.store (-1);
    ++nameVersion;
    return true;
}

void TurbinProcessor::randomise (const juce::String& section)
{
    if (isDemo) return;
    pushUndo();
    juce::Random r;
    auto rnd = [&] (float lo, float hi) { return lo + (hi - lo) * r.nextFloat(); };
    auto pick = [&] (std::initializer_list<float> c) { return *(c.begin() + r.nextInt ((int) c.size())); };
    const bool all = section == "allt";
    auto is = [&] (const char* s) { return all || section == s; };

    if (section == "xy")   // nya riktningar för XY-plattan
    {
        setParam ("xy_fro", (float) r.nextInt (1000));
        return;
    }
    if (section == "ackord")   // bara egen tärning, SLUMPA ALLT rör inte ackordmaskinen
    {
        setParam ("ack", (float) (1 + r.nextInt (kNumAck - 1)));
        setParam ("ack_rytm", pick ({ 1, 1, 2, 3, 4, 5, 0, 6 }));
        setParam ("ack_vandra", pick ({ 0, 2, 3, 3, 4 }));
        setParam ("ack_sprid", rnd (0.0f, 0.8f));
        setParam ("ack_liv", rnd (0.0f, 0.5f));
        return;
    }
    for (int o = 0; o < 2; ++o)
    {
        if (! is (o == 0 ? "a" : "b")) continue;
        setParam (oid (o, "tab"), (float) r.nextInt (kNumTables));
        setParam (oid (o, "pos"), rnd (0.0f, 1.0f));
        setParam (oid (o, "vrid"), r.nextFloat() < 0.5f ? 0.0f : (float) (1 + r.nextInt (kNumWarps - 1)));
        setParam (oid (o, "vridm"), rnd (0.0f, 0.6f));
        setParam (oid (o, "uni"), pick ({ 1, 1, 3, 5 }));
        setParam (oid (o, "det"), rnd (0.1f, 0.35f));
        setParam (oid (o, "sprid"), rnd (0.4f, 1.0f));
        if (o == 0) { setParam ("a_niva", rnd (0.7f, 0.85f)); setParam ("a_okt", 0); setParam ("a_semi", 0); setParam ("a_fin", 0); }
        else
        {
            setParam ("b_niva", rnd (0.0f, 0.6f));
            setParam ("b_okt", pick ({ -1, 0, 0, 1 }));
            setParam ("b_semi", pick ({ 0, 0, 7, 12, -5 }));
            setParam ("b_fin", rnd (-8.0f, 8.0f));
        }
    }
    if (is ("nav"))
    {
        setParam ("nav_kvot", pick ({ 0.5f, 1.0f, 2.0f, 3.0f, 4.0f }));
        setParam ("nav_a", rnd (0.0f, 0.35f)); setParam ("nav_b", rnd (0.0f, 0.3f));
        setParam ("b_till_a", r.nextBool() ? 0.0f : rnd (0.0f, 0.3f));
    }
    if (is ("brus")) { setParam ("brus", r.nextFloat() < 0.6f ? 0.0f : rnd (0.02f, 0.25f)); setParam ("brusfarg", rnd (0.2f, 1.0f)); }
    if (is ("driv")) { setParam ("driv_typ", r.nextFloat() < 0.8f ? (float) (1 + r.nextInt (kNumDrives - 1)) : 0.0f); setParam ("driv", rnd (0.05f, 0.5f)); }
    if (is ("f1"))
    {
        const float t = pick ({ (float) FLp24, (float) FLp24, (float) FLp12, (float) FStege, (float) FBp, (float) FFormant });
        setParam ("f1_typ", t);
        setParam ("f1_frek", rnd (0.35f, 0.8f));
        setParam ("f1_res", t == (float) FStege ? rnd (0.2f, 0.85f) : rnd (0.05f, 0.6f));
        setParam ("f1_env", rnd (-0.1f, 0.6f)); setParam ("f1_key", rnd (0.3f, 0.7f));
    }
    if (is ("f2"))
    {
        setParam ("f2_typ", pick ({ (float) FAv, (float) FAv, (float) FLp12, (float) FHp, (float) FNotch, (float) FKam }));
        setParam ("f2_frek", rnd (0.3f, 0.95f)); setParam ("f2_res", rnd (0.05f, 0.4f));
        setParam ("rutt", (float) r.nextInt (2));
    }
    auto env = [&] (const char* e, bool slowOk)
    {
        const bool slow = slowOk && r.nextFloat() < 0.25f;
        setParam (juce::String (e) + "_a", slow ? rnd (0.5f, 1.5f) : rnd (0.001f, 0.3f));
        setParam (juce::String (e) + "_d", rnd (0.2f, 1.5f));
        setParam (juce::String (e) + "_s", rnd (0.3f, 1.0f));
        setParam (juce::String (e) + "_r", rnd (0.05f, 1.2f));
    };
    if (is ("amp")) env ("amp", true);
    if (is ("e2")) env ("e2", false);
    if (is ("e3")) { env ("e3", true); setParam ("e3_loop", r.nextFloat() < 0.3f ? 1.0f : 0.0f); }
    for (int l = 0; l < 2; ++l)
    {
        if (! is (l == 0 ? "lfo1" : "lfo2")) continue;
        setParam (lfid (l, "form"), (float) r.nextInt (kNumLfoShapes));
        setParam (lfid (l, "hast"), rnd (0.1f, 6.0f));
        setParam (lfid (l, "synk"), r.nextFloat() < 0.4f ? 0.0f : (float) (3 + r.nextInt (10)));
        setParam (lfid (l, "om"), r.nextBool() ? 1.0f : 0.0f);
    }
    if (is ("steg"))
    {
        for (int k = 0; k < kSteps; ++k)
        {
            float v = r.nextFloat() < 0.45f ? rnd (0.2f, 1.0f) : rnd (-1.0f, -0.2f);
            if (k % 4 == 0) v = std::max (v, 0.4f);   // ettorna betonas, så det känns som techno
            setParam ("steg_" + juce::String (k + 1), v);
        }
        setParam ("steg_len", pick ({ 16, 16, 8, 12, 7, 5 }));
        setParam ("steg_takt", pick ({ 2, 2, 4, 1 }));
        setParam ("steg_glid", rnd (0.0f, 0.3f));
    }
    if (is ("sladdar"))
    {
        // skriv bara över sladdar som inte är makron (makrona hör till presetet)
        struct Route { int src, dst; float lo, hi; };
        static const Route good[] = {
            { SrcLfo1, DstAPos, 0.1f, 0.4f }, { SrcLfo2, DstF1Cut, 0.05f, 0.25f }, { SrcEnv3, DstBPos, 0.2f, 0.6f }, { SrcSteg, DstF1Cut, 0.2f, 0.45f },
            { SrcVel, DstF1Cut, 0.1f, 0.3f }, { SrcModhjul, DstAVrid, 0.3f, 0.7f }, { SrcSlump, DstPan, 0.3f, 0.7f }, { SrcEnv2, DstNavMangd, 0.2f, 0.6f },
            { SrcAmp, DstDriv, 0.1f, 0.4f }, { SrcLfo1, DstBVrid, 0.1f, 0.4f }, { SrcSteg, DstAPos, 0.1f, 0.35f }, { SrcEnv3, DstF2Cut, 0.1f, 0.4f },
            { SrcTryck, DstF1Cut, 0.2f, 0.5f }, { SrcLfo2, DstDetune, 0.05f, 0.2f } };
        std::vector<int> free;
        for (int i = 0; i < kSlots; ++i)
        {
            const int src = (int) apvts.getRawParameterValue (mid (i, "kalla"))->load();
            if (src < SrcMakro1) { free.push_back (i); setParam (mid (i, "kalla"), 0); setParam (mid (i, "mal"), 0); setParam (mid (i, "mangd"), 0); }
        }
        const int want = std::min ((int) free.size(), 3 + r.nextInt (4));
        for (int k = 0; k < want; ++k)
        {
            const auto& g = good[r.nextInt ((int) std::size (good))];
            setParam (mid (free[(size_t) k], "kalla"), (float) g.src);
            setParam (mid (free[(size_t) k], "mal"), (float) g.dst);
            setParam (mid (free[(size_t) k], "mangd"), rnd (g.lo, g.hi));
        }
    }
    if (is ("chorus")) { setParam ("ch_mix", rnd (0.0f, 0.5f)); setParam ("ch_hast", rnd (0.1f, 0.7f)); setParam ("ch_djup", rnd (0.2f, 0.7f)); }
    if (is ("delay")) { setParam ("dl_tid", (float) r.nextInt (7)); setParam ("dl_aterk", rnd (0.2f, 0.6f)); setParam ("dl_ton", rnd (0.3f, 0.7f)); setParam ("dl_mix", rnd (0.0f, 0.35f)); setParam ("dl_pingpong", r.nextBool() ? 1.0f : 0.0f); }
    if (is ("reverb")) { setParam ("rv_storlek", rnd (0.4f, 0.95f)); setParam ("rv_damp", rnd (0.3f, 0.7f)); setParam ("rv_mix", rnd (0.0f, 0.45f)); }
    currentPreset.store (-1);
    juce::String macros[kMacros];
    for (int m = 0; m < kMacros; ++m) macros[m] = macroName (m);
    const auto base = patchName().upToFirstOccurrenceOf (juce::String::fromUTF8 (" (slump)"), false, false);
    setNames (base + juce::String::fromUTF8 (" (slump)"), macros);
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
    if (isDemo) return false;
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
    if (isDemo) return false;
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
    if (isDemo) return; // demon sparar inget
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
