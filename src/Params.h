#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "Synth.h"
#include "Turbinen.h"
#include <map>

namespace tb
{
inline juce::String u8 (const char* s) { return juce::String::fromUTF8 (s); }
inline juce::String oid (int o, const char* n) { return juce::String (o == 0 ? "a_" : "b_") + n; }
inline juce::String fid (int f, const char* n) { return juce::String (f == 0 ? "f1_" : "f2_") + n; }
inline juce::String lfid (int l, const char* n) { return juce::String (l == 0 ? "lfo1_" : "lfo2_") + n; }
inline juce::String mid (int i, const char* n) { return "m" + juce::String (i + 1) + "_" + n; }

inline juce::StringArray tableNames() { juce::StringArray a; for (int i = 0; i < kNumTables; ++i) a.add (u8 (tableName (i))); return a; }
inline juce::StringArray warpNames() { return { "AV", u8 ("BÖJ"), "SPEGEL", "SYNK", "KVANT" }; }
inline juce::StringArray filterNames() { return { "AV", "LP 12", "LP 24", "BP", "HP", "NOTCH", "STEGE", "KAM", "FORMANT" }; }
inline juce::StringArray driveNames() { return { "AV", u8 ("RÖR"), "VIK", "KROSS", "LIKRIKT" }; }
inline juce::StringArray lfoNames() { return { "SINUS", "TRIANGEL", u8 ("SÅG UPP"), u8 ("SÅG NED"), "FYRKANT", "S&H", "MJUK SLUMP" }; }
inline juce::StringArray srcNames() { juce::StringArray a; for (int i = 0; i < kNumSrc; ++i) a.add (u8 (srcName (i))); return a; }
inline juce::StringArray dstNames() { juce::StringArray a; for (int i = 0; i < kNumDst; ++i) a.add (u8 (dstName (i))); return a; }

inline juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout l;
    auto pct = [] (float v, int) { return String (juce::roundToInt (v * 100.0f)) + " %"; };
    auto bip = [] (float v, int) { return (v > 0 ? "+" : "") + String (juce::roundToInt (v * 100.0f)); };
    auto secs = [] (float v, int) { return v < 1.0f ? String (juce::roundToInt (v * 1000.0f)) + " ms" : String (v, 2) + " s"; };
    auto ints = [] (float v, int) { return String (juce::roundToInt (v)); };
    auto addF = [&] (const String& id, const String& name, NormalisableRange<float> r, float def, std::function<String (float, int)> fmt = nullptr)
    {
        auto attrs = AudioParameterFloatAttributes();
        if (fmt) attrs = attrs.withStringFromValueFunction (fmt);
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, r, def, attrs));
    };
    auto addC = [&] (const String& id, const String& name, const StringArray& c, int def) { l.add (std::make_unique<AudioParameterChoice> (ParameterID { id, 1 }, name, c, def)); };
    auto addB = [&] (const String& id, const String& name, bool def) { l.add (std::make_unique<AudioParameterBool> (ParameterID { id, 1 }, name, def)); };
    auto timeRange = [] (float lo, float hi) { NormalisableRange<float> r (lo, hi); r.setSkewForCentre (lo + (hi - lo) * 0.08f); return r; };

    for (int o = 0; o < 2; ++o)
    {
        const String n = o == 0 ? "A " : "B ";
        addC (oid (o, "tab"), n + "tabell", tableNames(), o == 0 ? 1 : 0);
        addF (oid (o, "pos"), n + "position", { 0.0f, 1.0f }, 0.0f, pct);
        addC (oid (o, "vrid"), n + "vridning", warpNames(), 0);
        addF (oid (o, "vridm"), n + u8 ("vridmängd"), { 0.0f, 1.0f }, 0.0f, pct);
        addF (oid (o, "okt"), n + "oktav", { -3.0f, 3.0f, 1.0f }, 0.0f, ints);
        addF (oid (o, "semi"), n + "halvton", { -12.0f, 12.0f, 1.0f }, 0.0f, ints);
        addF (oid (o, "fin"), n + "fin", { -100.0f, 100.0f }, 0.0f, [] (float v, int) { return String (juce::roundToInt (v)) + " c"; });
        addF (oid (o, "niva"), n + u8 ("nivå"), { 0.0f, 1.0f }, o == 0 ? 0.8f : 0.0f, pct);
        addF (oid (o, "uni"), n + "unison", { 1.0f, 7.0f, 1.0f }, 1.0f, ints);
        addF (oid (o, "det"), n + "detune", { 0.0f, 1.0f }, 0.25f, pct);
        addF (oid (o, "sprid"), n + "spridning", { 0.0f, 1.0f }, 0.6f, pct);
    }
    { NormalisableRange<float> r (0.25f, 16.0f); r.setSkewForCentre (2.0f); addF ("nav_kvot", "Nav kvot", r, 2.0f, [] (float v, int) { return String (v, 2); }); }
    addF ("nav_a", u8 ("Nav → A"), { 0.0f, 1.0f }, 0.0f, pct);
    addF ("nav_b", u8 ("Nav → B"), { 0.0f, 1.0f }, 0.0f, pct);
    addF ("b_till_a", u8 ("B → A"), { 0.0f, 1.0f }, 0.0f, pct);
    addF ("brus", "Brus", { 0.0f, 1.0f }, 0.0f, pct);
    addF ("brusfarg", u8 ("Brusfärg"), { 0.0f, 1.0f }, 0.6f, pct);
    for (int f = 0; f < 2; ++f)
    {
        const String n = f == 0 ? "F1 " : "F2 ";
        addC (fid (f, "typ"), n + "typ", filterNames(), f == 0 ? 2 : 0);
        addF (fid (f, "frek"), n + "frekvens", { 0.0f, 1.0f }, f == 0 ? 0.72f : 0.9f,
              [] (float v, int) { const float hz = 20.0f * std::pow (1000.0f, v); return hz < 1000 ? String (juce::roundToInt (hz)) + " Hz" : String (hz / 1000.0f, 1) + " kHz"; });
        addF (fid (f, "res"), n + "resonans", { 0.0f, 1.0f }, 0.15f, pct);
        addF (fid (f, "env"), n + "env 2", { -1.0f, 1.0f }, 0.0f, bip);
        addF (fid (f, "key"), n + "tangent", { 0.0f, 1.0f }, 0.5f, pct);
    }
    addC ("rutt", "Filterrutt", { "SERIE", "PARALLELL" }, 0);
    addC ("driv_typ", "Driv typ", driveNames(), 1);
    addF ("driv", "Driv", { 0.0f, 1.0f }, 0.15f, pct);
    auto env = [&] (const char* p, const String& n, float a, float d, float s, float r)
    {
        addF (String (p) + "_a", n + " attack", timeRange (0.0005f, 8.0f), a, secs);
        addF (String (p) + "_d", n + " decay", timeRange (0.005f, 10.0f), d, secs);
        addF (String (p) + "_s", n + " sustain", { 0.0f, 1.0f }, s, pct);
        addF (String (p) + "_r", n + " release", timeRange (0.005f, 12.0f), r, secs);
    };
    env ("amp", "Amp", 0.003f, 0.4f, 0.8f, 0.25f);
    env ("e2", "Env 2", 0.003f, 0.35f, 0.0f, 0.3f);
    env ("e3", "Env 3", 0.2f, 0.8f, 0.5f, 0.6f);
    addB ("e3_loop", "Env 3 loop", false);
    addF ("niva", u8 ("Nivå"), { 0.0f, 1.0f }, 0.7f, pct);
    addF ("anslag", "Anslag", { 0.0f, 1.0f }, 0.5f, pct);
    for (int lf = 0; lf < 2; ++lf)
    {
        const String n = lf == 0 ? "LFO 1 " : "LFO 2 ";
        addC (lfid (lf, "form"), n + "form", lfoNames(), 0);
        NormalisableRange<float> r (0.01f, 30.0f); r.setSkewForCentre (2.0f);
        addF (lfid (lf, "hast"), n + "fart", r, lf == 0 ? 1.0f : 0.25f, [] (float v, int) { return String (v, 2) + " Hz"; });
        addC (lfid (lf, "synk"), n + "synk", syncNames(), lf == 0 ? 5 : 11);
        addB (lfid (lf, "om"), n + "omstart", false);
    }
    for (int s = 0; s < kSteps; ++s) addF ("steg_" + String (s + 1), "Steg " + String (s + 1), { -1.0f, 1.0f }, (s % 4 == 0) ? 0.6f : (s % 2 == 0 ? 0.0f : -0.3f), bip);
    addF ("steg_len", u8 ("Steglängd"), { 1.0f, 16.0f, 1.0f }, 16.0f, ints);
    addC ("steg_takt", "Stegtakt", stepRateNames(), 2);
    addF ("steg_glid", "Stegglid", { 0.0f, 1.0f }, 0.1f, pct);
    for (int i = 0; i < kSlots; ++i)
    {
        addC (mid (i, "kalla"), "Mod " + String (i + 1) + u8 (" källa"), srcNames(), 0);
        addC (mid (i, "mal"), "Mod " + String (i + 1) + u8 (" mål"), dstNames(), 0);
        addF (mid (i, "mangd"), "Mod " + String (i + 1) + u8 (" mängd"), { -1.0f, 1.0f }, 0.0f, bip);
    }
    for (int m = 0; m < kMacros; ++m) addF ("makro" + String (m + 1), "Makro " + String (m + 1), { 0.0f, 1.0f }, 0.0f, pct);
    addC ("rostlage", u8 ("Röstläge"), { "POLY", "MONO", "LEGATO" }, 0);
    addF ("glid", "Glid", { 0.0f, 1.0f }, 0.0f, pct);
    addF ("bojning", u8 ("Böjning"), { 1.0f, 24.0f, 1.0f }, 2.0f, ints);
    addF ("poly", "Polyfoni", { 1.0f, 16.0f, 1.0f }, 12.0f, ints);
    addF ("ch_hast", "Chorus fart", { 0.0f, 1.0f }, 0.35f, pct);
    addF ("ch_djup", "Chorus djup", { 0.0f, 1.0f }, 0.45f, pct);
    addF ("ch_mix", "Chorus mix", { 0.0f, 1.0f }, 0.0f, pct);
    addC ("dl_tid", "Delay tid", delayNames(), 2);
    addF ("dl_aterk", u8 ("Delay återkoppling"), { 0.0f, 0.95f }, 0.35f, pct);
    addF ("dl_ton", "Delay ton", { 0.0f, 1.0f }, 0.55f, pct);
    addF ("dl_mix", "Delay mix", { 0.0f, 1.0f }, 0.0f, pct);
    addB ("dl_pingpong", "Ping-pong", true);
    addF ("rv_storlek", "Reverb storlek", { 0.0f, 1.0f }, 0.6f, pct);
    addF ("rv_damp", u8 ("Reverb dämpning"), { 0.0f, 1.0f }, 0.45f, pct);
    addF ("rv_mix", "Reverb mix", { 0.0f, 1.0f }, 0.0f, pct);
    addF ("bredd", "Bredd", { 0.0f, 2.0f }, 1.0f, pct);
    addF ("master", "Master", { -24.0f, 6.0f, 0.1f }, -3.0f, [] (float v, int) { return String (v, 1) + " dB"; });
    // TURBIN 2: VARVTAL och ACKORDMASKINEN (byts inte när du väljer ljud)
    addF ("varv", "Varvtal", { 0.0f, 1.0f }, 0.0f, pct);
    addF ("trog", u8 ("Tröghet"), { 0.0f, 1.0f }, 0.45f, pct);
    addC ("ack", "Ackord", ackNames(), 0);
    addC ("ack_rytm", "Ackordrytm", rytmNames(), 0);
    addC ("ack_vandra", "Vandra", vandraNames(), 0);
    addF ("ack_sprid", "Spridning", { 0.0f, 1.0f }, 0.0f, pct);
    addF ("ack_liv", "Liv", { 0.0f, 1.0f }, 0.0f, pct);
    addB ("ack_sjalv", u8 ("Själv"), false);
    // TURBIN 2.1: HALLEN (rum stämt efter ackordet), NÖDSTOPP och ÖVERVARV (byts inte när du väljer ljud)
    addF ("hallen", "Hallen", { 0.0f, 1.0f }, 0.0f, pct);
    addF ("hall_tid", "Hallens tid", { 0.0f, 1.0f }, 0.5f, pct);
    addF ("hall_ljus", "Hallens ljus", { 0.0f, 1.0f }, 0.5f, pct);
    addB ("nodstopp", u8 ("Nödstopp"), false);
    addB ("overvarv", u8 ("Övervarv"), false);
    addC ("nod_tid", u8 ("Nödstoppets tid"), nodTidNames(), 2);
    // TURBIN 2.2: XY-PLATTAN – ett drag flyttar alla 8 makron (byts inte när du väljer ljud)
    addF ("xy_x", "XY X", { 0.0f, 1.0f }, 0.5f, pct);
    addF ("xy_y", "XY Y", { 0.0f, 1.0f }, 0.5f, pct);
    addF ("xy_djup", "XY djup", { 0.0f, 1.0f }, 0.7f, pct);
    addF ("xy_fro", u8 ("XY frö"), { 0.0f, 999.0f, 1.0f }, 0.0f, ints);
    return l;
}

// Pekare till råvärdena, så att ljudtråden slipper strängsökning.
struct ParamCache
{
    juce::AudioProcessorValueTreeState* st = nullptr;

    // Läser alla parametrar. Uppslag via id görs i en förberäknad tabell.
    void init (juce::AudioProcessorValueTreeState& s)
    {
        st = &s;
        for (auto* prm : s.processor.getParameters())
            if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (prm)) map[r->paramID] = s.getRawParameterValue (r->paramID);
        buildIds();   // görs här, inte i ljudtråden
    }
    float get (const juce::String& id) const { auto it = map.find (id); return it == map.end() ? 0.0f : it->second->load(); }

    void read (Params& P)
    {
        int k = 0;
        auto f = [&] { return ptrs[(size_t) k++]->load(); };
        for (int o = 0; o < 2; ++o)
        {
            auto& O = P.osc[o];
            O.table = (int) f(); O.pos = f(); O.warp = (int) f(); O.warpAmt = f(); O.oct = (int) std::lround (f()); O.semi = (int) std::lround (f());
            O.fine = f(); O.level = f(); O.unison = (int) std::lround (f()); O.detune = f(); O.spread = f();
        }
        P.navRatio = f(); P.navA = f(); P.navB = f(); P.bToA = f(); P.noise = f(); P.noiseColour = f();
        for (int i = 0; i < 2; ++i) { auto& F = P.filt[i]; F.type = (int) f(); F.cutoff = f(); F.res = f(); F.env = f(); F.key = f(); }
        P.route = (int) f(); P.driveMode = (int) f(); P.drive = f();
        for (auto* e : { &P.amp, &P.env2, &P.env3 }) { e->a = f(); e->d = f(); e->s = f(); e->r = f(); e->loop = false; }
        P.env3.loop = f() > 0.5f;
        P.level = f(); P.velSens = f();
        for (int i = 0; i < 2; ++i) { auto& L = P.lfo[i]; L.shape = (int) f(); L.rate = f(); L.sync = (int) f(); L.retrig = f() > 0.5f; }
        for (int s = 0; s < kSteps; ++s) P.steps[s] = f();
        P.stepLen = (int) std::lround (f()); P.stepRate = (int) f(); P.stepGlide = f();
        for (int i = 0; i < kSlots; ++i) { auto& S = P.slots[i]; S.src = (int) f(); S.dst = (int) f(); S.amt = f(); }
        for (int m = 0; m < kMacros; ++m) P.macro[m] = f();
        P.voiceMode = (int) f(); P.glide = f(); P.bendRange = (int) std::lround (f()); P.poly = (int) std::lround (f());
        P.chRate = f(); P.chDepth = f(); P.chMix = f();
        P.dlTime = (int) f(); P.dlFb = f(); P.dlTone = f(); P.dlMix = f(); P.pingpong = f() > 0.5f;
        P.rvSize = f(); P.rvDamp = f(); P.rvMix = f();
        P.width = f(); P.master = juce::Decibels::decibelsToGain (f());
    }

private:
    void buildIds()
    {
        for (int o = 0; o < 2; ++o)
            for (auto* n : { "tab", "pos", "vrid", "vridm", "okt", "semi", "fin", "niva", "uni", "det", "sprid" }) ids.add (oid (o, n));
        for (auto* n : { "nav_kvot", "nav_a", "nav_b", "b_till_a", "brus", "brusfarg" }) ids.add (n);
        for (int i = 0; i < 2; ++i) for (auto* n : { "typ", "frek", "res", "env", "key" }) ids.add (fid (i, n));
        for (auto* n : { "rutt", "driv_typ", "driv" }) ids.add (n);
        for (auto* e : { "amp", "e2", "e3" }) for (auto* n : { "_a", "_d", "_s", "_r" }) ids.add (juce::String (e) + n);
        for (auto* n : { "e3_loop", "niva", "anslag" }) ids.add (n);
        for (int i = 0; i < 2; ++i) for (auto* n : { "form", "hast", "synk", "om" }) ids.add (lfid (i, n));
        for (int s = 0; s < kSteps; ++s) ids.add ("steg_" + juce::String (s + 1));
        for (auto* n : { "steg_len", "steg_takt", "steg_glid" }) ids.add (n);
        for (int i = 0; i < kSlots; ++i) for (auto* n : { "kalla", "mal", "mangd" }) ids.add (mid (i, n));
        for (int m = 0; m < kMacros; ++m) ids.add ("makro" + juce::String (m + 1));
        for (auto* n : { "rostlage", "glid", "bojning", "poly", "ch_hast", "ch_djup", "ch_mix", "dl_tid", "dl_aterk", "dl_ton", "dl_mix", "dl_pingpong",
                         "rv_storlek", "rv_damp", "rv_mix", "bredd", "master" }) ids.add (n);
        for (auto& id : ids) { auto it = map.find (id); jassert (it != map.end()); ptrs.push_back (it->second); }
    }
    std::map<juce::String, std::atomic<float>*> map;
    juce::StringArray ids;
    std::vector<std::atomic<float>*> ptrs;
};
} // namespace tb
