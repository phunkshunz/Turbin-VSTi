#pragma once

// TURBIN – fabriksljuden. Runt 300 egna presets i 13 kategorier, byggda ur
// handgjorda recept per kategori med frödstyrda variationer, så att varje ljud
// är eget men alla låter genomarbetade. Varje preset kopplar sina 8 makron.

#include "Params.h"

namespace tb
{
struct Preset
{
    juce::String category, name;
    std::vector<std::pair<juce::String, float>> values;
    juce::String macroNames[kMacros];
};

namespace presetgen
{
struct PB
{
    Preset p;
    int nextSlot = 0;
    Rng r;
    explicit PB (uint32_t seed) : r (seed) {}
    void set (const juce::String& id, float v) { p.values.push_back ({ id, v }); }
    float rnd (float lo, float hi) { return lo + (hi - lo) * r.uni(); }
    int pick (std::initializer_list<int> c) { const int i = r.below ((int) c.size()); return *(c.begin() + i); }
    void slot (int src, int dst, float amt)
    {
        if (nextSlot >= kSlots) return;
        set (mid (nextSlot, "kalla"), (float) src); set (mid (nextSlot, "mal"), (float) dst); set (mid (nextSlot, "mangd"), amt);
        ++nextSlot;
    }
    void macro (int m, const char* name, int dst, float amt, float startValue = 0.0f)
    {
        p.macroNames[m] = juce::String::fromUTF8 (name);
        slot (SrcMakro1 + m, dst, amt);
        set ("makro" + juce::String (m + 1), startValue);
    }
    void osc (int o, int table, float pos, float level, int oct = 0, int semi = 0, float fine = 0, int uni = 1, float det = 0.25f, float spread = 0.6f, int warp = 0, float warpAmt = 0)
    {
        set (oid (o, "tab"), (float) table); set (oid (o, "pos"), pos); set (oid (o, "niva"), level);
        set (oid (o, "okt"), (float) oct); set (oid (o, "semi"), (float) semi); set (oid (o, "fin"), fine);
        set (oid (o, "uni"), (float) uni); set (oid (o, "det"), det); set (oid (o, "sprid"), spread);
        set (oid (o, "vrid"), (float) warp); set (oid (o, "vridm"), warpAmt);
    }
    void filt (int f, int type, float frek, float res, float env, float key = 0.5f)
    {
        set (fid (f, "typ"), (float) type); set (fid (f, "frek"), frek); set (fid (f, "res"), res); set (fid (f, "env"), env); set (fid (f, "key"), key);
    }
    void env (const char* e, float a, float d, float s, float rr)
    {
        set (juce::String (e) + "_a", a); set (juce::String (e) + "_d", d); set (juce::String (e) + "_s", s); set (juce::String (e) + "_r", rr);
    }
    void lfo (int l, int shape, float rate, int sync, bool retrig)
    {
        set (lfid (l, "form"), (float) shape); set (lfid (l, "hast"), rate); set (lfid (l, "synk"), (float) sync); set (lfid (l, "om"), retrig ? 1.0f : 0.0f);
    }
    void fx (float ch, float dl, float rv, int dlTime = 2, float fb = 0.35f, float size = 0.6f)
    {
        set ("ch_mix", ch); set ("dl_mix", dl); set ("rv_mix", rv); set ("dl_tid", (float) dlTime); set ("dl_aterk", fb); set ("rv_storlek", size);
    }
    void steps (std::initializer_list<float> v, int rate = 2, float glide = 0.1f)
    {
        int i = 0;
        for (float x : v) { set ("steg_" + juce::String (i + 1), x); ++i; }
        set ("steg_len", (float) i); set ("steg_takt", (float) rate); set ("steg_glid", glide);
    }
    void randomSteps (int len, float density, int rate = 2)
    {
        for (int i = 0; i < kSteps; ++i)
        {
            float v = r.uni() < density ? rnd (0.2f, 1.0f) : rnd (-1.0f, -0.2f);
            if (i % 4 == 0) v = std::max (v, 0.4f);
            set ("steg_" + juce::String (i + 1), v);
        }
        set ("steg_len", (float) len); set ("steg_takt", (float) rate); set ("steg_glid", rnd (0.0f, 0.25f));
    }
};

inline juce::String makeName (const char* const* a, int na, const char* const* b, int nb, int i, uint32_t salt)
{
    const int x = (int) (hash32 ((uint32_t) i * 7919u + salt) % (uint32_t) na);
    const int y = (int) ((hash32 ((uint32_t) i * 104729u + salt * 3u) + (uint32_t) i) % (uint32_t) nb);
    return juce::String::fromUTF8 (a[x]) + " " + juce::String::fromUTF8 (b[y]);
}

// ord i industri- och väderserien
static const char* kAdj[] = { "Tung", "Våt", "Kall", "Rostig", "Svart", "Djup", "Smord", "Het", "Grå", "Blank", "Sliten", "Rå", "Tät", "Mörk", "Ljus",
                              "Snabb", "Lång", "Kort", "Bred", "Smal", "Mjuk", "Hård", "Sjuk", "Fet", "Trött", "Vaken", "Nattlig", "Isig", "Ångande", "Dammig" };
static const char* kNoun[] = { "Turbin", "Kolv", "Ventil", "Smedja", "Kedja", "Valsverk", "Ånga", "Vägg", "Golv", "Hall", "Rör", "Nit", "Bult", "Lager",
                               "Drivaxel", "Remskiva", "Press", "Svets", "Gnista", "Spole", "Kondensor", "Kompressor", "Fläkt", "Kran", "Dimma",
                               "Puls", "Signal", "Kärna", "Hamn", "Kaj", "Dykare", "Skrov", "Propeller", "Fyr", "Tunnel", "Schakt" };

inline void basBase (PB& b)
{
    b.set ("rostlage", (float) b.pick ({ 0, 1, 2, 2 })); b.set ("glid", b.rnd (0.0f, 0.12f)); b.set ("poly", 8);
    b.env ("amp", 0.002f, b.rnd (0.3f, 1.2f), b.rnd (0.6f, 1.0f), b.rnd (0.05f, 0.18f));
    b.set ("master", -3.0f);
}

inline void build (std::vector<Preset>& out)
{
    auto add = [&] (PB& b, const char* cat, const juce::String& name) { b.p.category = juce::String::fromUTF8 (cat); b.p.name = name; out.push_back (b.p); };

    // ------------------------------------------------ INIT
    { PB b (1); b.osc (0, 1, 0.0f, 0.8f); b.filt (0, FLp24, 0.75f, 0.1f, 0.0f); b.macro (0, "FILTER", DstF1Cut, 0.6f); add (b, "INIT", "Ren Turbin"); }

    // ------------------------------------------------ BAS (40)
    for (int i = 0; i < 40; ++i)
    {
        PB b (hashMix (0xba5, (uint32_t) i));
        basBase (b);
        const int tab = b.pick ({ 1, 1, 2, 22, 10, 17, 16, 0 });
        b.osc (0, tab, b.rnd (0.0f, 0.6f), 0.8f, 0, 0, 0, b.r.chance (0.3f) ? 2 : 1, b.rnd (0.05f, 0.18f), 0.3f, b.r.chance (0.25f) ? WarpBoj : 0, b.rnd (0.1f, 0.5f));
        b.osc (1, 17, 0.0f, b.rnd (0.3f, 0.6f), -1);                       // sub en oktav ner
        b.filt (0, b.pick ({ FLp24, FLp24, FStege, FLp12 }), b.rnd (0.32f, 0.52f), b.rnd (0.1f, 0.45f), b.rnd (0.25f, 0.6f), 0.4f);
        b.env ("e2", 0.001f, b.rnd (0.08f, 0.35f), b.rnd (0.0f, 0.15f), 0.1f);
        b.set ("driv_typ", (float) b.pick ({ DrRor, DrRor, DrVik, DrKross })); b.set ("driv", b.rnd (0.15f, 0.5f));
        b.macro (0, "FILTER", DstF1Cut, 0.55f);
        b.macro (1, "TON", DstAPos, 0.6f);
        b.macro (2, "DRIV", DstDriv, 0.5f);
        b.macro (3, "RESONANS", DstF1Res, 0.5f);
        b.macro (4, "SUB", DstBNiva, 0.5f);
        b.macro (5, "VRID", DstAVrid, 0.7f);
        b.macro (6, "PUMP", DstVolym, -0.5f);
        b.macro (7, "RUM", DstReverb, 0.3f);
        b.slot (SrcVel, DstF1Cut, 0.2f);
        b.lfo (0, LSagNed, 2.0f, 7, false);
        add (b, "BAS", makeName (kAdj, 30, kNoun, 36, i, 1));
    }
    // ------------------------------------------------ SUB (12)
    for (int i = 0; i < 12; ++i)
    {
        PB b (hashMix (0x5b, (uint32_t) i));
        basBase (b);
        b.osc (0, b.pick ({ 17, 3, 19 }), b.rnd (0.0f, 0.25f), 0.85f);
        b.filt (0, FLp12, b.rnd (0.45f, 0.6f), 0.05f, b.rnd (0.0f, 0.2f), 0.3f);
        b.env ("e2", 0.001f, 0.12f, 0.0f, 0.1f);
        b.set ("driv_typ", (float) DrRor); b.set ("driv", b.rnd (0.05f, 0.3f));
        b.macro (0, "VÄRME", DstDriv, 0.5f); b.macro (1, "ÖVERTON", DstAPos, 0.5f); b.macro (2, "KLICK", DstF1Cut, 0.4f); b.macro (3, "BÖJ", DstAVrid, 0.6f);
        b.set ("a_vrid", (float) WarpBoj);
        add (b, "SUB", makeName (kAdj, 30, kNoun, 36, i, 2));
    }
    // ------------------------------------------------ SYRA (24)
    for (int i = 0; i < 24; ++i)
    {
        PB b (hashMix (0xac1d, (uint32_t) i));
        b.set ("rostlage", 2.0f); b.set ("glid", b.rnd (0.08f, 0.2f)); b.set ("master", -4.0f);
        const bool square = b.r.chance (0.4f);
        b.osc (0, b.r.chance (0.5f) ? 22 : 1, square ? 1.0f : b.rnd (0.0f, 0.4f), 0.8f);
        b.filt (0, FStege, b.rnd (0.28f, 0.42f), b.rnd (0.72f, 0.9f), b.rnd (0.45f, 0.75f), 0.5f);
        b.env ("amp", 0.002f, 0.3f, 0.85f, 0.06f);
        b.env ("e2", 0.001f, b.rnd (0.15f, 0.35f), 0.0f, 0.1f);
        b.set ("driv_typ", (float) b.pick ({ DrRor, DrRor, DrVik })); b.set ("driv", b.rnd (0.25f, 0.55f));
        b.slot (SrcVel, DstF1Cut, b.rnd (0.15f, 0.3f));             // accent
        if (b.r.chance (0.5f)) { b.randomSteps (16, 0.4f); b.slot (SrcSteg, DstF1Cut, b.rnd (0.15f, 0.35f)); }
        b.macro (0, "CUTOFF", DstF1Cut, 0.6f);
        b.macro (1, "RESONANS", DstF1Res, 0.3f);
        b.macro (2, "DRIV", DstDriv, 0.5f);
        b.macro (3, "FYRKANT", DstAPos, 0.9f);
        b.macro (4, "DELAY", DstDelay, 0.5f);
        b.macro (5, "STEGVERK", DstF1Cut, 0.0f);
        b.slot (SrcSteg, DstF1Cut, 0.0f);
        b.macro (6, "RUM", DstReverb, 0.35f);
        b.macro (7, "SKRIK", DstF1Res, 0.15f);
        b.fx (0.0f, b.rnd (0.0f, 0.15f), 0.05f, 2, 0.45f);
        add (b, "SYRA", makeName (kAdj, 30, kNoun, 36, i, 3));
    }
    // ------------------------------------------------ LEAD (28)
    for (int i = 0; i < 28; ++i)
    {
        PB b (hashMix (0x1ead, (uint32_t) i));
        b.set ("rostlage", (float) b.pick ({ 0, 2, 2 })); b.set ("glid", b.rnd (0.0f, 0.15f)); b.set ("master", -6.0f);
        const int uni = b.pick ({ 3, 5, 7 });
        b.osc (0, b.pick ({ 0, 1, 14, 7, 10, 6 }), b.rnd (0.1f, 0.7f), 0.75f, 0, 0, 0, uni, b.rnd (0.15f, 0.4f), 0.8f, b.pick ({ 0, 0, WarpSynk, WarpBoj }), b.rnd (0.1f, 0.5f));
        b.osc (1, b.pick ({ 1, 2, 10, 18 }), b.rnd (0.0f, 0.6f), b.rnd (0.3f, 0.6f), b.pick ({ 0, 1, -1 }), b.pick ({ 0, 0, 7, 12 }), b.rnd (-8.0f, 8.0f), 3, 0.2f, 0.7f);
        b.filt (0, FLp24, b.rnd (0.55f, 0.75f), b.rnd (0.15f, 0.4f), b.rnd (0.1f, 0.4f));
        b.env ("amp", 0.005f, 0.8f, 0.85f, b.rnd (0.2f, 0.5f));
        b.env ("e2", 0.002f, b.rnd (0.3f, 0.8f), 0.3f, 0.4f);
        b.lfo (0, LSinus, b.rnd (0.2f, 1.5f), 0, false);
        b.slot (SrcLfo1, DstAPos, b.rnd (0.05f, 0.2f));
        b.slot (SrcModhjul, DstATon, 0.0f);
        b.lfo (1, LTriangel, 5.5f, 0, true); b.slot (SrcModhjul, DstTonhojd, 0.02f);
        b.macro (0, "FILTER", DstF1Cut, 0.5f); b.macro (1, "RÖRELSE", DstAPos, 0.5f); b.macro (2, "BREDD", DstDetune, 0.4f); b.macro (3, "SYNK", DstAVrid, 0.6f);
        b.macro (4, "FM", DstNavMangd, 0.8f); b.set ("nav_a", b.rnd (0.0f, 0.25f)); b.set ("nav_kvot", (float) b.pick ({ 1, 2, 3 }));
        b.macro (5, "DRIV", DstDriv, 0.5f); b.macro (6, "DELAY", DstDelay, 0.4f); b.macro (7, "RUM", DstReverb, 0.4f);
        b.fx (b.rnd (0.0f, 0.3f), b.rnd (0.1f, 0.3f), b.rnd (0.1f, 0.25f), b.pick ({ 2, 3, 6 }), 0.4f, 0.6f);
        add (b, "LEAD", makeName (kAdj, 30, kNoun, 36, i, 4));
    }
    // ------------------------------------------------ STAB (32)
    for (int i = 0; i < 32; ++i)
    {
        PB b (hashMix (0x57ab, (uint32_t) i));
        b.set ("rostlage", 0.0f); b.set ("master", -6.0f);
        b.osc (0, b.pick ({ 10, 5, 2, 1, 16, 4 }), b.rnd (0.0f, 0.6f), 0.75f, 0, 0, 0, b.pick ({ 1, 3 }), 0.15f, 0.5f);
        b.osc (1, b.pick ({ 5, 1, 11 }), b.rnd (0.0f, 0.5f), b.rnd (0.2f, 0.5f), 0, b.pick ({ 0, 7, 12, 3 }));
        b.filt (0, b.pick ({ FLp24, FLp12, FBp, FStege }), b.rnd (0.35f, 0.55f), b.rnd (0.2f, 0.6f), b.rnd (0.3f, 0.6f));
        b.env ("amp", 0.001f, b.rnd (0.15f, 0.45f), 0.0f, b.rnd (0.1f, 0.3f));
        b.env ("e2", 0.001f, b.rnd (0.1f, 0.3f), 0.0f, 0.2f);
        b.macro (0, "FILTER", DstF1Cut, 0.5f); b.macro (1, "TON", DstAPos, 0.6f); b.macro (2, "EKO", DstDelay, 0.5f); b.macro (3, "RUM", DstReverb, 0.5f);
        b.macro (4, "RESONANS", DstF1Res, 0.4f); b.macro (5, "DRIV", DstDriv, 0.5f); b.macro (6, "KÖR", DstChorus, 0.5f); b.macro (7, "LÄNGD", DstVolym, 0.0f);
        b.fx (b.rnd (0.1f, 0.4f), b.rnd (0.2f, 0.4f), b.rnd (0.2f, 0.4f), b.pick ({ 2, 2, 4, 1 }), b.rnd (0.4f, 0.65f), 0.7f);
        b.set ("dl_ton", b.rnd (0.3f, 0.55f));
        add (b, "STAB", makeName (kAdj, 30, kNoun, 36, i, 5));
    }
    // ------------------------------------------------ PAD (32)
    for (int i = 0; i < 32; ++i)
    {
        PB b (hashMix (0x9ad, (uint32_t) i));
        b.set ("master", -8.0f); b.set ("poly", 12);
        b.osc (0, b.pick ({ 23, 4, 11, 0, 14, 15 }), b.rnd (0.1f, 0.6f), 0.7f, 0, 0, 0, b.pick ({ 5, 7 }), b.rnd (0.2f, 0.4f), 0.95f);
        b.osc (1, b.pick ({ 23, 5, 0, 12 }), b.rnd (0.0f, 0.7f), b.rnd (0.3f, 0.6f), b.pick ({ 0, 1, -1 }), b.pick ({ 0, 7, 0 }), b.rnd (-6, 6), 5, 0.3f, 0.9f);
        b.filt (0, FLp24, b.rnd (0.5f, 0.68f), b.rnd (0.05f, 0.25f), b.rnd (0.05f, 0.25f));
        b.env ("amp", b.rnd (0.4f, 2.0f), 1.5f, 0.85f, b.rnd (1.5f, 4.0f));
        b.env ("e2", b.rnd (0.8f, 2.5f), 2.0f, 0.5f, 2.0f);
        b.lfo (0, LSinus, b.rnd (0.05f, 0.25f), 0, false); b.lfo (1, LMjuk, b.rnd (0.1f, 0.4f), 0, false);
        b.slot (SrcLfo1, DstAPos, b.rnd (0.15f, 0.35f)); b.slot (SrcLfo2, DstBPos, b.rnd (0.1f, 0.3f)); b.slot (SrcLfo2, DstF1Cut, 0.08f);
        b.macro (0, "LJUS", DstF1Cut, 0.5f); b.macro (1, "RÖRELSE", DstAPos, 0.5f); b.macro (2, "BREDD", DstDetune, 0.4f); b.macro (3, "RUM", DstReverb, 0.4f);
        b.macro (4, "SKIMMER", DstBNiva, 0.4f); b.macro (5, "BRUS", DstBrus, 0.3f); b.macro (6, "KÖR", DstChorus, 0.5f); b.macro (7, "MÖRKER", DstF1Res, 0.3f);
        b.fx (b.rnd (0.3f, 0.6f), b.rnd (0.0f, 0.2f), b.rnd (0.35f, 0.6f), 4, 0.5f, b.rnd (0.7f, 0.95f));
        add (b, "PAD", makeName (kAdj, 30, kNoun, 36, i, 6));
    }
    // ------------------------------------------------ PLOCK (20)
    for (int i = 0; i < 20; ++i)
    {
        PB b (hashMix (0x9100, (uint32_t) i));
        b.set ("master", -6.0f);
        b.osc (0, b.pick ({ 11, 8, 1, 9, 2 }), b.rnd (0.1f, 0.6f), 0.8f, 0, 0, 0, b.pick ({ 1, 2 }), 0.1f, 0.5f);
        b.osc (1, b.pick ({ 11, 17 }), b.rnd (0.0f, 0.5f), b.rnd (0.0f, 0.4f), 1);
        b.filt (0, FLp24, b.rnd (0.3f, 0.5f), b.rnd (0.1f, 0.4f), b.rnd (0.45f, 0.75f));
        b.env ("amp", 0.001f, b.rnd (0.18f, 0.5f), 0.0f, b.rnd (0.15f, 0.4f));
        b.env ("e2", 0.001f, b.rnd (0.08f, 0.25f), 0.0f, 0.2f);
        b.macro (0, "FILTER", DstF1Cut, 0.5f); b.macro (1, "TON", DstAPos, 0.5f); b.macro (2, "EKO", DstDelay, 0.5f); b.macro (3, "RUM", DstReverb, 0.4f);
        b.macro (4, "FM", DstNavMangd, 0.6f); b.set ("nav_a", b.rnd (0.0f, 0.3f)); b.set ("nav_kvot", (float) b.pick ({ 2, 3, 4 }));
        b.fx (0.1f, b.rnd (0.15f, 0.35f), b.rnd (0.15f, 0.3f), b.pick ({ 2, 5 }), 0.45f, 0.6f);
        add (b, "PLOCK", makeName (kAdj, 30, kNoun, 36, i, 7));
    }
    // ------------------------------------------------ KLANG (16)
    for (int i = 0; i < 16; ++i)
    {
        PB b (hashMix (0xc1a, (uint32_t) i));
        b.set ("master", -7.0f);
        b.osc (0, b.pick ({ 8, 9, 11, 3 }), b.rnd (0.1f, 0.5f), 0.75f);
        b.osc (1, b.pick ({ 11, 17, 3 }), b.rnd (0.0f, 0.3f), b.rnd (0.2f, 0.5f), b.pick ({ 1, 2 }));
        b.set ("nav_kvot", (float) b.pick ({ 2, 3, 4, 7 })); b.set ("nav_a", b.rnd (0.2f, 0.5f));
        b.filt (0, FLp12, b.rnd (0.6f, 0.85f), 0.1f, b.rnd (0.0f, 0.3f));
        b.env ("amp", 0.002f, b.rnd (0.8f, 2.5f), b.rnd (0.0f, 0.3f), b.rnd (0.6f, 1.5f));
        b.env ("e2", 0.001f, b.rnd (0.3f, 1.2f), 0.0f, 0.5f);
        b.slot (SrcEnv2, DstNavMangd, b.rnd (0.3f, 0.7f));
        b.macro (0, "METALL", DstNavMangd, 0.6f); b.macro (1, "LJUS", DstF1Cut, 0.5f); b.macro (2, "RUM", DstReverb, 0.4f); b.macro (3, "KÖR", DstChorus, 0.5f);
        b.fx (b.rnd (0.1f, 0.4f), b.rnd (0.0f, 0.2f), b.rnd (0.2f, 0.4f), 3, 0.4f, 0.75f);
        add (b, "KLANG", makeName (kAdj, 30, kNoun, 36, i, 8));
    }
    // ------------------------------------------------ ATMO (24)
    for (int i = 0; i < 24; ++i)
    {
        PB b (hashMix (0xa7a0, (uint32_t) i));
        b.set ("master", -9.0f);
        b.osc (0, b.pick ({ 12, 23, 20, 6, 15 }), b.rnd (0.0f, 1.0f), 0.65f, 0, 0, 0, b.pick ({ 3, 5, 7 }), b.rnd (0.2f, 0.5f), 1.0f);
        b.osc (1, b.pick ({ 23, 12, 3 }), b.rnd (0.0f, 1.0f), b.rnd (0.2f, 0.5f), b.pick ({ -1, 0, 1 }));
        b.set ("brus", b.rnd (0.0f, 0.35f)); b.set ("brusfarg", b.rnd (0.2f, 0.8f));
        b.filt (0, b.pick ({ FKam, FFormant, FBp, FLp24 }), b.rnd (0.3f, 0.7f), b.rnd (0.3f, 0.7f), b.rnd (-0.2f, 0.3f));
        b.filt (1, b.pick ({ FAv, FLp12, FHp }), b.rnd (0.1f, 0.8f), 0.1f, 0.0f);
        b.set ("rutt", (float) b.pick ({ 0, 1 }));
        b.env ("amp", b.rnd (0.5f, 4.0f), 2.0f, 0.9f, b.rnd (2.0f, 6.0f));
        b.env ("e3", b.rnd (0.5f, 3.0f), b.rnd (1.0f, 4.0f), 0.3f, 2.0f); b.set ("e3_loop", 1.0f);
        b.lfo (0, LMjuk, b.rnd (0.05f, 0.3f), 0, true); b.lfo (1, LSH, b.rnd (0.5f, 4.0f), b.pick ({ 0, 5, 7 }), false);
        b.slot (SrcLfo1, DstAPos, b.rnd (0.2f, 0.5f)); b.slot (SrcEnv3, DstF1Cut, b.rnd (0.1f, 0.4f)); b.slot (SrcLfo2, DstBPos, b.rnd (0.0f, 0.4f));
        b.slot (SrcSlump, DstPan, 0.6f);
        b.macro (0, "DIMMA", DstBrus, 0.5f); b.macro (1, "RÖRELSE", DstAPos, 0.6f); b.macro (2, "FILTER", DstF1Cut, 0.5f); b.macro (3, "RUM", DstReverb, 0.5f);
        b.macro (4, "KAOS", DstAVrid, 0.6f); b.set ("a_vrid", (float) b.pick ({ WarpKvant, WarpSpegel, WarpBoj }));
        b.macro (5, "EKO", DstDelay, 0.5f); b.macro (6, "TÄTHET", DstDetune, 0.5f); b.macro (7, "RESONANS", DstF1Res, 0.4f);
        b.fx (b.rnd (0.2f, 0.6f), b.rnd (0.1f, 0.35f), b.rnd (0.45f, 0.75f), b.pick ({ 3, 4 }), b.rnd (0.5f, 0.75f), b.rnd (0.8f, 1.0f));
        add (b, "ATMO", makeName (kAdj, 30, kNoun, 36, i, 9));
    }
    // ------------------------------------------------ SEKVENS (24)
    for (int i = 0; i < 24; ++i)
    {
        PB b (hashMix (0x5e9, (uint32_t) i));
        b.set ("master", -6.0f); b.set ("rostlage", (float) b.pick ({ 0, 1 }));
        b.osc (0, b.pick ({ 1, 22, 0, 14, 7, 2 }), b.rnd (0.0f, 0.6f), 0.8f, 0, 0, 0, b.pick ({ 1, 3 }), 0.2f, 0.6f);
        b.osc (1, b.pick ({ 17, 1, 2 }), 0.0f, b.rnd (0.2f, 0.5f), -1);
        b.filt (0, b.pick ({ FLp24, FStege, FBp }), b.rnd (0.3f, 0.5f), b.rnd (0.3f, 0.7f), b.rnd (0.1f, 0.4f));
        b.env ("amp", 0.002f, 0.5f, 0.9f, 0.15f);
        b.randomSteps (b.pick ({ 16, 16, 12, 8, 7 }), b.rnd (0.3f, 0.6f), b.pick ({ 2, 2, 4, 0 }));
        b.slot (SrcSteg, DstF1Cut, b.rnd (0.25f, 0.5f));
        b.slot (SrcSteg, DstAPos, b.rnd (0.0f, 0.3f));
        b.lfo (0, LTriangel, 1.0f, b.pick ({ 9, 11, 12 }), false); b.slot (SrcLfo1, DstF1Res, b.rnd (0.05f, 0.2f));
        b.lfo (1, LSagNed, 2.0f, 5, false); b.slot (SrcLfo2, DstVolym, b.rnd (-0.5f, -0.2f));   // pump i takt
        b.macro (0, "FILTER", DstF1Cut, 0.5f); b.macro (1, "STEGVERK", DstF1Cut, 0.0f); b.slot (SrcSteg, DstF1Cut, 0.0f);
        b.macro (2, "PUMP", DstVolym, -0.4f); b.macro (3, "TON", DstAPos, 0.5f); b.macro (4, "DRIV", DstDriv, 0.5f); b.macro (5, "EKO", DstDelay, 0.5f);
        b.macro (6, "RUM", DstReverb, 0.4f); b.macro (7, "RESONANS", DstF1Res, 0.3f);
        b.fx (0.0f, b.rnd (0.1f, 0.3f), b.rnd (0.05f, 0.2f), b.pick ({ 2, 5 }), 0.45f, 0.6f);
        add (b, "SEKVENS", makeName (kAdj, 30, kNoun, 36, i, 10));
    }
    // ------------------------------------------------ PERK (16)
    for (int i = 0; i < 16; ++i)
    {
        PB b (hashMix (0x9e4c, (uint32_t) i));
        b.set ("master", -5.0f);
        b.osc (0, b.pick ({ 3, 17, 6, 11, 18 }), b.rnd (0.0f, 0.5f), 0.8f);
        b.set ("brus", b.rnd (0.0f, 0.6f)); b.set ("brusfarg", b.rnd (0.3f, 1.0f));
        b.filt (0, b.pick ({ FBp, FLp24, FKam, FFormant }), b.rnd (0.3f, 0.7f), b.rnd (0.2f, 0.6f), b.rnd (0.2f, 0.6f));
        b.env ("amp", 0.0005f, b.rnd (0.05f, 0.35f), 0.0f, b.rnd (0.05f, 0.25f));
        b.env ("e2", 0.0005f, b.rnd (0.01f, 0.08f), 0.0f, 0.05f);
        b.slot (SrcEnv2, DstATon, b.rnd (0.2f, 0.9f));     // tonhöjdsenvelope: kick, tom, zap
        b.slot (SrcEnv2, DstNavMangd, b.rnd (0.0f, 0.5f)); b.set ("nav_a", b.rnd (0.0f, 0.4f));
        b.macro (0, "TON", DstATon, 0.4f); b.macro (1, "SMÄLL", DstBrus, 0.5f); b.macro (2, "FILTER", DstF1Cut, 0.5f); b.macro (3, "RUM", DstReverb, 0.4f);
        b.fx (0.0f, b.rnd (0.0f, 0.2f), b.rnd (0.0f, 0.3f), 1, 0.4f, 0.4f);
        add (b, "PERK", makeName (kAdj, 30, kNoun, 36, i, 11));
    }
    // ------------------------------------------------ FX (16)
    for (int i = 0; i < 16; ++i)
    {
        PB b (hashMix (0xeff, (uint32_t) i));
        b.set ("master", -9.0f);
        b.osc (0, b.pick ({ 7, 12, 20, 13, 6 }), b.rnd (0.0f, 1.0f), 0.7f, 0, 0, 0, b.pick ({ 3, 5, 7 }), b.rnd (0.3f, 0.8f), 1.0f, WarpSynk, b.rnd (0.0f, 0.4f));
        b.set ("brus", b.rnd (0.1f, 0.5f));
        b.filt (0, b.pick ({ FBp, FKam, FHp, FLp24 }), b.rnd (0.2f, 0.6f), b.rnd (0.4f, 0.8f), 0.0f);
        b.env ("amp", b.rnd (0.01f, 2.0f), 4.0f, 1.0f, b.rnd (1.0f, 4.0f));
        b.env ("e3", b.rnd (2.0f, 8.0f), 4.0f, 1.0f, 2.0f);
        const bool riser = b.r.chance (0.6f);
        b.slot (SrcEnv3, DstTonhojd, riser ? b.rnd (0.3f, 1.0f) : -b.rnd (0.3f, 1.0f));
        b.slot (SrcEnv3, DstF1Cut, riser ? 0.6f : -0.6f);
        b.slot (SrcEnv3, DstAVrid, 0.8f);
        b.lfo (0, LSH, b.rnd (4.0f, 16.0f), b.pick ({ 0, 3 }), true); b.slot (SrcLfo1, DstPan, 0.7f);
        b.macro (0, "SVEP", DstTonhojd, 0.5f); b.macro (1, "FILTER", DstF1Cut, 0.5f); b.macro (2, "BRUS", DstBrus, 0.5f); b.macro (3, "RUM", DstReverb, 0.5f);
        b.fx (0.3f, b.rnd (0.2f, 0.5f), b.rnd (0.4f, 0.8f), 3, 0.6f, 0.95f);
        add (b, "FX", makeName (kAdj, 30, kNoun, 36, i, 12));
    }
    // ------------------------------------------------ RÖST (12)
    for (int i = 0; i < 12; ++i)
    {
        PB b (hashMix (0x7057, (uint32_t) i));
        b.set ("master", -7.0f);
        b.osc (0, b.pick ({ 15, 4 }), b.rnd (0.0f, 1.0f), 0.8f, 0, 0, 0, b.pick ({ 1, 3 }), 0.2f, 0.6f);
        b.osc (1, 1, 0.0f, b.rnd (0.1f, 0.35f));
        b.filt (0, FFormant, b.rnd (0.2f, 0.8f), b.rnd (0.3f, 0.7f), 0.0f, 0.0f);
        b.filt (1, FLp12, 0.8f, 0.1f, 0.0f);
        b.env ("amp", b.rnd (0.005f, 0.2f), 0.5f, 0.8f, 0.3f);
        b.lfo (0, b.pick ({ LSinus, LMjuk, LTriangel }), b.rnd (0.3f, 3.0f), b.pick ({ 0, 5, 7, 9 }), false);
        b.slot (SrcLfo1, DstF1Cut, b.rnd (0.2f, 0.5f)); b.slot (SrcLfo1, DstAPos, b.rnd (0.1f, 0.4f));
        b.macro (0, "VOKAL", DstF1Cut, 0.7f); b.macro (1, "MUN", DstAPos, 0.7f); b.macro (2, "RUM", DstReverb, 0.4f); b.macro (3, "KÖR", DstChorus, 0.5f);
        b.fx (b.rnd (0.2f, 0.5f), b.rnd (0.1f, 0.3f), b.rnd (0.2f, 0.4f), 2, 0.4f, 0.7f);
        add (b, "RÖST", makeName (kAdj, 30, kNoun, 36, i, 13));
    }
    // ------------------------------------------------ DUB (24): byggda för ACKORDMASKINEN
    // Mörka ackordstötar med långt eko och rum. Sätt ACKORD på DUB eller MOLL 7 och RYTM på STAB.
    static const char* dubNamn[24] = { "Kammarstöt", "Rökkanal", "Dimkammare", "Ångeko", "Pannrum", "Kylkör", "Grå Kanal", "Betongdub",
                                       "Tunnelstöt", "Nattskift", "Ventilkör", "Rostackord", "Långt Eko", "Hallstöt", "Djupkanal", "Ljudlös Hall",
                                       "Kondens", "Svalt Rum", "Sotkör", "Bakrum", "Dubbelkammare", "Stilla Ånga", "Mörkt Valv", "Sista Tåget" };
    for (int i = 0; i < 24; ++i)
    {
        PB b (hashMix (0xd0b, (uint32_t) i));
        b.set ("master", -8.0f); b.set ("poly", 16);
        const bool pad = i >= 16;   // de sista åtta är långa ackord för TAKT och VANDRA
        b.osc (0, b.pick ({ 1, 5, 1, 0, 10 }), b.rnd (0.0f, 0.4f), 0.75f, 0, 0, 0, b.pick ({ 1, 3, 3 }), b.rnd (0.08f, 0.2f), 0.6f);
        b.osc (1, b.pick ({ 5, 1, 23 }), b.rnd (0.0f, 0.4f), b.rnd (0.15f, 0.4f), b.pick ({ 0, -1 }), 0, b.rnd (-8.0f, 8.0f));
        b.filt (0, b.pick ({ FLp24, FLp24, FStege, FLp12 }), b.rnd (0.3f, 0.45f), b.rnd (0.15f, 0.45f), pad ? b.rnd (0.05f, 0.2f) : b.rnd (0.3f, 0.55f));
        b.filt (1, FHp, b.rnd (0.12f, 0.2f), 0.1f, 0.0f, 0.0f);   // inget mullrande under kicken
        if (pad) b.env ("amp", b.rnd (0.05f, 0.4f), 1.0f, 0.8f, b.rnd (0.8f, 2.0f));
        else     b.env ("amp", 0.001f, b.rnd (0.2f, 0.5f), 0.0f, b.rnd (0.15f, 0.35f));
        b.env ("e2", 0.001f, pad ? b.rnd (0.6f, 2.0f) : b.rnd (0.12f, 0.35f), pad ? 0.3f : 0.0f, 0.3f);
        b.lfo (0, LMjuk, b.rnd (0.05f, 0.25f), 0, false);
        b.slot (SrcLfo1, DstF1Cut, b.rnd (0.04f, 0.12f));
        b.macro (0, "FILTER", DstF1Cut, 0.45f); b.macro (1, "EKO", DstDelay, 0.5f); b.macro (2, "RUM", DstReverb, 0.5f); b.macro (3, "RESONANS", DstF1Res, 0.4f);
        b.macro (4, "TON", DstAPos, 0.5f); b.macro (5, "DRIV", DstDriv, 0.4f); b.macro (6, "KÖR", DstChorus, 0.5f); b.macro (7, "BREDD", DstDetune, 0.5f);
        b.fx (b.rnd (0.15f, 0.35f), pad ? b.rnd (0.15f, 0.3f) : b.rnd (0.3f, 0.5f), b.rnd (0.3f, 0.55f), b.pick ({ 2, 2, 4, 6 }), b.rnd (0.55f, 0.72f), 0.85f);
        b.set ("dl_ton", b.rnd (0.25f, 0.45f));
        add (b, "DUB", juce::String::fromUTF8 (dubNamn[i]));
    }
}
} // namespace presetgen

inline const std::vector<Preset>& presets()
{
    static const std::vector<Preset> all = []
    {
        std::vector<Preset> v;
        presetgen::build (v);
        // dubbletter av namn får en siffra
        std::map<juce::String, int> seen;
        for (auto& p : v)
        {
            const int n = ++seen[p.name];
            if (n > 1) p.name << " " << juce::String (n);
        }
        return v;
    }();
    return all;
}

inline juce::StringArray presetCategories()
{
    juce::StringArray c;
    for (const auto& p : presets()) c.addIfNotAlreadyThere (p.category);
    return c;
}
} // namespace tb
