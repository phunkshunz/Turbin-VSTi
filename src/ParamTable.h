#pragma once

#include "Engine.h"

// VALV: alla rattar på ett ställe. Pluginet bygger sina parametrar härifrån,
// presets och testprogrammet använder samma tabell.
namespace valv
{
enum P
{
    // OSC
    WaveA, SkewA, OctA, LevelB, WaveB, SemiB, FineB, Sub, Noise, Fm, Fold, Spread,
    // FILTER
    FMode, Cutoff, Reso, FEnv, FKey, FDrive, Accent,
    // KUVERT
    FA, FD, FS, FR, AA, AD, AS, AR,
    // LFO
    LfoWave, LfoSync, LfoRate, LfoDiv, LfoCut, LfoPitch, LfoAmp,
    // SPEL
    Mode, Glide,
    // EFFEKT
    Drive, EkoDiv, EkoFb, EkoTone, EkoMix, RumSize, RumMix, Vol,
    NumParams
};

enum class Kind { Float, Int, Choice, Bool };

struct ParamDef
{
    const char* id;
    const char* name;     // UTF-8
    Kind kind;
    float min, max, def, centre; // centre: värdet i mitten av ratten (för log-rattar), 0 = linjär
    const char* unit;
    std::initializer_list<const char*> choices;
};

inline const char* const* lfoDivNames()
{
    static const char* n[] = { "4 takter", "2 takter", "1 takt", "1/2", "1/4", "1/8", "1/16", "1/4 T", "1/8 T", "1/8 punkt" };
    return n;
}
inline float lfoDivBeats (int i)
{
    static const float b[] = { 16.0f, 8.0f, 4.0f, 2.0f, 1.0f, 0.5f, 0.25f, 2.0f / 3.0f, 1.0f / 3.0f, 0.75f };
    return b[juce::jlimit (0, 9, i)];
}
inline float ekoDivBeats (int i)
{
    static const float b[] = { 0.25f, 0.5f, 0.75f, 1.0f, 1.5f, 1.0f / 3.0f, 2.0f / 3.0f, 0.375f };
    return b[juce::jlimit (0, 7, i)];
}

inline const std::array<ParamDef, NumParams>& paramDefs()
{
    static const std::array<ParamDef, NumParams> d {{
        { "waveA",   "VÅG A",     Kind::Float, 0.0f, 1.0f, 0.0f, 0, "", {} },
        { "skewA",   "SKEV",      Kind::Float, 0.0f, 1.0f, 0.0f, 0, "", {} },
        { "octA",    "OKTAV",     Kind::Int,  -2.0f, 1.0f, 0.0f, 0, "", {} },
        { "levelB",  "OSC B",     Kind::Float, 0.0f, 1.0f, 0.5f, 0, "", {} },
        { "waveB",   "VÅG B",     Kind::Float, 0.0f, 1.0f, 0.0f, 0, "", {} },
        { "semiB",   "B TON",     Kind::Int, -24.0f, 24.0f, 0.0f, 0, "st", {} },
        { "fineB",   "B FIN",     Kind::Float, -50.0f, 50.0f, 7.0f, 0, "c", {} },
        { "sub",     "SUB",       Kind::Float, 0.0f, 1.0f, 0.3f, 0, "", {} },
        { "noise",   "BRUS",      Kind::Float, 0.0f, 1.0f, 0.0f, 0, "", {} },
        { "fm",      "FM",        Kind::Float, 0.0f, 1.0f, 0.0f, 0, "", {} },
        { "fold",    "VECK",      Kind::Float, 0.0f, 1.0f, 0.0f, 0, "", {} },
        { "spread",  "BREDD",     Kind::Float, 0.0f, 1.0f, 0.3f, 0, "", {} },

        { "fmode",   "FILTER",    Kind::Choice, 0.0f, 2.0f, 0.0f, 0, "", { "Ladder 24", "Acid 18", "Mjuk 12" } },
        { "cutoff",  "CUTOFF",    Kind::Float, 30.0f, 18000.0f, 1200.0f, 800.0f, "Hz", {} },
        { "reso",    "RESONANS",  Kind::Float, 0.0f, 1.0f, 0.25f, 0, "", {} },
        { "fenv",    "ENV-MOD",   Kind::Float, -1.0f, 1.0f, 0.4f, 0, "", {} },
        { "fkey",    "TANGENT",   Kind::Float, 0.0f, 1.0f, 0.3f, 0, "", {} },
        { "fdrive",  "DRIV IN",   Kind::Float, 0.0f, 1.0f, 0.2f, 0, "", {} },
        { "accent",  "ACCENT",    Kind::Float, 0.0f, 1.0f, 0.4f, 0, "", {} },

        { "fa",      "F ATTACK",  Kind::Float, 0.001f, 4.0f, 0.002f, 0.15f, "s", {} },
        { "fd",      "F DECAY",   Kind::Float, 0.005f, 6.0f, 0.3f, 0.4f, "s", {} },
        { "fs",      "F SUSTAIN", Kind::Float, 0.0f, 1.0f, 0.0f, 0, "", {} },
        { "fr",      "F RELEASE", Kind::Float, 0.005f, 8.0f, 0.2f, 0.5f, "s", {} },
        { "aa",      "ATTACK",    Kind::Float, 0.001f, 4.0f, 0.002f, 0.15f, "s", {} },
        { "ad",      "DECAY",     Kind::Float, 0.005f, 6.0f, 0.4f, 0.4f, "s", {} },
        { "as",      "SUSTAIN",   Kind::Float, 0.0f, 1.0f, 0.8f, 0, "", {} },
        { "ar",      "RELEASE",   Kind::Float, 0.005f, 8.0f, 0.15f, 0.5f, "s", {} },

        { "lfoWave", "LFO-FORM",  Kind::Choice, 0.0f, 3.0f, 0.0f, 0, "", { "Sinus", "Triangel", "Fyrkant", "Slump" } },
        { "lfoSync", "TAKT",      Kind::Bool,  0.0f, 1.0f, 1.0f, 0, "", {} },
        { "lfoRate", "HASTIGHET", Kind::Float, 0.05f, 20.0f, 2.0f, 1.5f, "Hz", {} },
        { "lfoDiv",  "TAKTDEL",   Kind::Choice, 0.0f, 9.0f, 4.0f, 0, "", { "4 takter", "2 takter", "1 takt", "1/2", "1/4", "1/8", "1/16", "1/4 T", "1/8 T", "1/8 punkt" } },
        { "lfoCut",  "TILL FILTER", Kind::Float, -1.0f, 1.0f, 0.0f, 0, "", {} },
        { "lfoPitch","TILL TON",  Kind::Float, 0.0f, 12.0f, 0.0f, 1.0f, "st", {} },
        { "lfoAmp",  "TILL VOLYM",Kind::Float, 0.0f, 1.0f, 0.0f, 0, "", {} },

        { "mode",    "SPELSÄTT",  Kind::Choice, 0.0f, 2.0f, 0.0f, 0, "", { "Poly", "Mono", "Bunden" } },
        { "glide",   "GLID",      Kind::Float, 0.0f, 2.0f, 0.0f, 0.2f, "s", {} },

        { "drive",   "DRIV",      Kind::Float, 0.0f, 1.0f, 0.0f, 0, "", {} },
        { "ekoDiv",  "EKO-TID",   Kind::Choice, 0.0f, 7.0f, 2.0f, 0, "", { "1/16", "1/8", "1/8 punkt", "1/4", "1/4 punkt", "1/8 T", "1/4 T", "3/16" } },
        { "ekoFb",   "EKO-ÅTER",  Kind::Float, 0.0f, 0.7f, 0.35f, 0, "", {} },
        { "ekoTone", "EKO-TON",   Kind::Float, 0.0f, 1.0f, 0.5f, 0, "", {} },
        { "ekoMix",  "EKO",       Kind::Float, 0.0f, 1.0f, 0.0f, 0, "", {} },
        { "rumSize", "RUM-STORLEK", Kind::Float, 0.0f, 1.0f, 0.5f, 0, "", {} },
        { "rumMix",  "RUM",       Kind::Float, 0.0f, 1.0f, 0.0f, 0, "", {} },
        { "vol",     "VOLYM",     Kind::Float, -24.0f, 12.0f, 0.0f, 0, "dB", {} },
    }};
    return d;
}

inline int indexOf (const juce::String& id)
{
    const auto& d = paramDefs();
    for (int i = 0; i < NumParams; ++i) if (id == d[(size_t) i].id) return i;
    return -1;
}

// Från rattvärden (riktiga enheter) till motorns Params.
inline Params toParams (const std::array<float, NumParams>& v, double bpm)
{
    Params p;
    auto i = [&] (P k) { return (int) std::round (v[(size_t) k]); };
    p.waveA = v[WaveA]; p.skewA = v[SkewA]; p.octA = i (OctA);
    p.levelB = v[LevelB]; p.waveB = v[WaveB]; p.semiB = (float) i (SemiB); p.fineB = v[FineB];
    p.sub = v[Sub]; p.noise = v[Noise]; p.fm = v[Fm]; p.fold = v[Fold]; p.spread = v[Spread];
    p.fmode = i (FMode); p.cutoff = v[Cutoff]; p.reso = v[Reso]; p.fenv = v[FEnv]; p.fkey = v[FKey];
    p.fdrive = v[FDrive]; p.accent = v[Accent];
    p.fa = v[FA]; p.fd = v[FD]; p.fs = v[FS]; p.fr = v[FR];
    p.aa = v[AA]; p.ad = v[AD]; p.as = v[AS]; p.ar = v[AR];
    p.lfoWave = i (LfoWave);
    const double beatSec = 60.0 / juce::jlimit (30.0, 300.0, bpm);
    p.lfoHz = v[LfoSync] > 0.5f ? (float) (1.0 / (beatSec * lfoDivBeats (i (LfoDiv)))) : v[LfoRate];
    p.lfoCut = v[LfoCut]; p.lfoPitch = v[LfoPitch]; p.lfoAmp = v[LfoAmp];
    p.playMode = i (Mode); p.glide = v[Glide];
    p.drive = v[Drive];
    p.ekoSec = (float) (beatSec * ekoDivBeats (i (EkoDiv)));
    p.ekoFb = v[EkoFb]; p.ekoTone = v[EkoTone]; p.ekoMix = v[EkoMix];
    p.rumSize = v[RumSize]; p.rumMix = v[RumMix];
    p.gain = juce::Decibels::decibelsToGain (v[Vol]);
    return p;
}

inline std::array<float, NumParams> defaultValues()
{
    std::array<float, NumParams> v {};
    for (int k = 0; k < NumParams; ++k) v[(size_t) k] = paramDefs()[(size_t) k].def;
    return v;
}
} // namespace valv
