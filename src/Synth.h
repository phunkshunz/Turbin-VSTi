#pragma once

// TURBIN – ljudmotorn. Polyfon vågtabells- och fasmodulationssynth.
// Röster renderas i dubbel samplingsfrekvens (2x översampling) och filtreras ner,
// så att vågtabeller, synk, FM och mättnad låter rent även högt upp.

#include <juce_dsp/juce_dsp.h>
#include "Tables.h"

namespace tb
{
constexpr int kMaxVoices = 16;
constexpr int kMaxUnison = 7;
constexpr int kSlots = 16;
constexpr int kMacros = 8;
constexpr int kSteps = 16;

// ------------------------------------------------------------ modulering
enum Src { SrcAv = 0, SrcEnv2, SrcEnv3, SrcLfo1, SrcLfo2, SrcSteg, SrcVel, SrcKey, SrcModhjul, SrcTryck, SrcSlump, SrcAmp,
           SrcMakro1, SrcVarvtal = SrcMakro1 + kMacros, kNumSrc };
enum Dst { DstAv = 0, DstAPos, DstATon, DstANiva, DstAVrid, DstBPos, DstBTon, DstBNiva, DstBVrid, DstNavMangd, DstNavKvot, DstBtillA,
           DstBrus, DstF1Cut, DstF1Res, DstF2Cut, DstF2Res, DstDriv, DstPan, DstVolym, DstLfo1Hast, DstLfo2Hast, DstDetune, DstTonhojd,
           DstChorus, DstDelay, DstReverb, kNumDst };

inline const char* srcName (int i)
{
    static const char* n[] = { "AV", "ENV 2", "ENV 3", "LFO 1", "LFO 2", "STEGVERK", "ANSLAG", "TANGENT", "MODHJUL", "TRYCK", "SLUMP", "AMP-ENV",
                               "MAKRO 1", "MAKRO 2", "MAKRO 3", "MAKRO 4", "MAKRO 5", "MAKRO 6", "MAKRO 7", "MAKRO 8", "VARVTAL" };
    return n[juce::jlimit (0, kNumSrc - 1, i)];
}
inline const char* dstName (int i)
{
    static const char* n[] = { "AV", "A POSITION", "A TON", "A NIVÅ", "A VRID", "B POSITION", "B TON", "B NIVÅ", "B VRID", "NAV MÄNGD", "NAV KVOT",
                               "B → A", "BRUS", "F1 FREKVENS", "F1 RESONANS", "F2 FREKVENS", "F2 RESONANS", "DRIV", "PANORERING", "VOLYM",
                               "LFO 1 FART", "LFO 2 FART", "UNISON BREDD", "TONHÖJD", "CHORUS", "DELAY", "REVERB" };
    return n[juce::jlimit (0, kNumDst - 1, i)];
}

enum Warp { WarpAv = 0, WarpBoj, WarpSpegel, WarpSynk, WarpKvant, kNumWarps };
enum FType { FAv = 0, FLp12, FLp24, FBp, FHp, FNotch, FStege, FKam, FFormant, kNumFTypes };
enum Drive { DrAv = 0, DrRor, DrVik, DrKross, DrLikrikt, kNumDrives };
enum LfoShape { LSinus = 0, LTriangel, LSagUpp, LSagNed, LFyrkant, LSH, LMjuk, kNumLfoShapes };
enum VoiceMode { VmPoly = 0, VmMono, VmLegato };

// ------------------------------------------------------------ parametrar (ögonblicksbild)
struct OscP { int table = 0; float pos = 0, warpAmt = 0; int warp = 0, oct = 0, semi = 0; float fine = 0, level = 0.8f; int unison = 1; float detune = 0.2f, spread = 0.5f; };
struct FiltP { int type = FLp24; float cutoff = 0.7f, res = 0.2f, env = 0.0f, key = 0.5f; };
struct EnvP { float a = 0.005f, d = 0.3f, s = 0.7f, r = 0.3f; bool loop = false; };
struct LfoP { int shape = 0; float rate = 2.0f; int sync = 0; bool retrig = false; };
struct Slot { int src = 0, dst = 0; float amt = 0.0f; };

struct Params
{
    OscP osc[2];
    float navRatio = 2.0f, navA = 0.0f, navB = 0.0f, bToA = 0.0f;
    float noise = 0.0f, noiseColour = 0.5f;
    FiltP filt[2];
    int route = 0;
    int driveMode = DrRor; float drive = 0.2f;
    EnvP amp, env2, env3;
    float level = 0.8f, velSens = 0.6f;
    LfoP lfo[2];
    float steps[kSteps] {};
    int stepLen = 16, stepRate = 2; float stepGlide = 0.1f;
    Slot slots[kSlots];
    float macro[kMacros] {};
    int voiceMode = VmPoly; float glide = 0.0f; int bendRange = 2, poly = 16;
    float chRate = 0.4f, chDepth = 0.4f, chMix = 0.0f;
    int dlTime = 2; float dlFb = 0.35f, dlTone = 0.5f, dlMix = 0.0f; bool pingpong = true;
    float rvSize = 0.6f, rvDamp = 0.5f, rvMix = 0.0f;
    float width = 1.0f, master = 1.0f;
    float varv = 0.0f;   // VARVTAL just nu (källa för sladdarna)
};

inline double syncBeats (int i)   // LFO-synk: 0 = fri
{
    static const double b[] = { 0, 1.0 / 8, 1.0 / 6, 1.0 / 4, 1.0 / 3, 1.0 / 2, 2.0 / 3, 1, 1.5, 2, 3, 4, 8, 16, 32 };
    return b[juce::jlimit (0, 14, i)];
}
inline juce::StringArray syncNames() { return { "FRI", "1/32", "1/16T", "1/16", "1/8T", "1/8", "1/4T", "1/4", "1/4.", "1/2", "1/2.", "1 TAKT", "2 TAKTER", "4 TAKTER", "8 TAKTER" }; }
inline double stepBeats (int i) { static const double b[] = { 0.125, 0.1666667, 0.25, 0.3333333, 0.5, 1.0 }; return b[juce::jlimit (0, 5, i)]; }
inline juce::StringArray stepRateNames() { return { "1/32", "1/16T", "1/16", "1/8T", "1/8", "1/4" }; }
inline double delayBeats (int i) { static const double b[] = { 0.25, 0.5, 0.75, 1.0, 1.5, 0.3333333, 0.6666667 }; return b[juce::jlimit (0, 6, i)]; }
inline juce::StringArray delayNames() { return { "1/16", "1/8", "1/8.", "1/4", "1/4.", "1/8T", "1/4T" }; }

// Hur mycket VRID breddar spektrumet (fasförvrängning lägger till övertoner ovanför tabellens).
inline float warpSpread (int warp, float amt)
{
    switch (warp)
    {
        case WarpSynk:   return 1.0f + amt * 7.0f;
        case WarpBoj:    return 1.0f + amt * 4.0f;
        case WarpSpegel: return 1.0f + amt * 1.5f;
        case WarpKvant:  return 1.0f + amt * 3.0f;
        default:         return 1.0f;
    }
}

// ------------------------------------------------------------ envelope
struct Env
{
    enum Stage { Idle, Attack, Decay, Sustain, Release };
    Stage stage = Idle;
    float v = 0, sr = 96000;
    void noteOn (bool legato) { if (! legato || stage == Idle || stage == Release) stage = Attack; }
    void noteOff() { if (stage != Idle) stage = Release; }
    void kill() { stage = Idle; v = 0; }
    bool active() const { return stage != Idle; }
    // n sampel framåt (kontrollhastighet eller per sampel)
    float tick (const EnvP& p, int n = 1)
    {
        const float dt = (float) n / sr;
        switch (stage)
        {
            case Attack:
            {
                const float a = std::max (0.0005f, p.a);
                v += dt / a * (1.08f - v * 0.08f);   // nästan linjär, lite rundad
                if (v >= 1.0f) { v = 1.0f; stage = Decay; }
                break;
            }
            case Decay:
            {
                const float c = 1.0f - std::exp (-dt / std::max (0.001f, p.d * 0.35f));
                v += (p.s - v) * c;
                if (std::fabs (v - p.s) < 0.0005f) { v = p.s; stage = p.loop ? Release : Sustain; }
                break;
            }
            case Sustain: v = p.s; break;
            case Release:
            {
                const float c = 1.0f - std::exp (-dt / std::max (0.001f, p.r * 0.3f));
                v += (0.0f - v) * c;
                if (v < 0.0001f) { v = 0.0f; stage = p.loop ? Attack : Idle; }
                break;
            }
            case Idle: default: v = 0; break;
        }
        return v;
    }
};

// ------------------------------------------------------------ LFO
inline float lfoShape (int shape, float ph, float& hold, float& prevHold, uint32_t& rnd, bool wrapped)
{
    switch (shape)
    {
        case LSinus: return std::sin (kTwoPi * ph);
        case LTriangel: return 1.0f - 4.0f * std::fabs (ph - 0.5f);
        case LSagUpp: return 2.0f * ph - 1.0f;
        case LSagNed: return 1.0f - 2.0f * ph;
        case LFyrkant: return ph < 0.5f ? 1.0f : -1.0f;
        case LSH:
            if (wrapped) { rnd = hash32 (rnd + 0x9e37); hold = hashFloat (rnd) * 2.0f - 1.0f; }
            return hold;
        case LMjuk: default:
            if (wrapped) { prevHold = hold; rnd = hash32 (rnd + 0x9e37); hold = hashFloat (rnd) * 2.0f - 1.0f; }
            { const float s = 0.5f - 0.5f * std::cos (ph * kPi); return lerpf (prevHold, hold, s); }
    }
}

// ------------------------------------------------------------ filter
struct Filter
{
    Svf a[2], b[2];                // två steg per kanal
    Svf fm[2][3];                  // formant
    DelayLine comb[2];
    float combZ[2] {}, combLen = 100, combFb = 0.5f;
    float lad[2][4] {}, ladG = 0.5f, ladK = 0.0f;
    int type = FAv;
    float sr = 96000;
    void prepare (float s) { sr = s; comb[0].prepare ((int) (s / 20.0f) + 8); comb[1].prepare ((int) (s / 20.0f) + 8); reset(); }
    void reset()
    {
        for (int c = 0; c < 2; ++c) { a[c].reset(); b[c].reset(); for (auto& f : fm[c]) f.reset(); comb[c].clear(); combZ[c] = 0; for (auto& z : lad[c]) z = 0; }
    }
    void set (int t, float hz, float res)
    {
        if (t != type) { type = t; reset(); }
        hz = clampf (hz, 20.0f, sr * 0.45f);
        res = clampf (res, 0.0f, 1.0f);
        switch (type)
        {
            case FLp12: case FBp: case FHp: case FNotch:
            { const float q = 0.5f + res * res * 18.0f; a[0].set (hz, q, sr); a[1].set (hz, q, sr); break; }
            case FLp24:
            {
                const float q = 0.54f + res * res * 12.0f;
                a[0].set (hz, 0.54f, sr); a[1].set (hz, 0.54f, sr); b[0].set (hz, q, sr); b[1].set (hz, q, sr);
                break;
            }
            case FStege:
            {
                const float g = std::tan (kPi * hz / sr);
                ladG = g / (1.0f + g);
                ladK = res * 4.1f;
                break;
            }
            case FKam:
                combLen = clampf (sr / hz, 2.0f, (float) comb[0].mask - 4.0f);
                combFb = 0.2f + res * 0.77f;
                break;
            case FFormant:
            {
                static const float F[5][3] = { { 800, 1150, 2900 }, { 400, 2000, 2550 }, { 290, 2250, 3000 }, { 450, 800, 2830 }, { 325, 700, 2530 } };
                // frekvensratten blir vokal: 20 Hz..20 kHz -> a, e, i, o, u
                const float x = clampf (std::log2 (hz / 20.0f) / std::log2 (1000.0f), 0.0f, 1.0f) * 4.0f;
                const int i0 = std::min (3, (int) x); const float f = x - (float) i0;
                for (int c = 0; c < 2; ++c)
                    for (int j = 0; j < 3; ++j) fm[c][j].set (lerpf (F[i0][j], F[i0 + 1][j], f), 4.0f + res * 16.0f, sr);
                break;
            }
            default: break;
        }
    }
    float tick (int c, float x)
    {
        switch (type)
        {
            case FLp12: return a[c].lp (x);
            case FLp24: return b[c].lp (a[c].lp (x));
            case FBp: return a[c].bp (x) * 1.4f;
            case FHp: return a[c].hp (x);
            case FNotch: { const auto o = a[c].tick (x); return o.lp + o.hp; }
            case FStege:
            {
                // fyrpolig stege med mättad återkoppling
                const float in = tanhFast (x - ladK * lad[c][3]);
                float y = in;
                for (int k = 0; k < 4; ++k)
                {
                    const float v = (y - lad[c][k]) * ladG;
                    const float out = v + lad[c][k];
                    lad[c][k] = out + v;
                    y = out;
                }
                return y * (1.0f + ladK * 0.35f);
            }
            case FKam:
            {
                const float d = comb[c].read (combLen);
                combZ[c] += 0.6f * (d - combZ[c]);
                comb[c].push (x + combZ[c] * combFb);
                return (x + d) * 0.6f;
            }
            case FFormant: return (fm[c][0].bp (x) * 1.0f + fm[c][1].bp (x) * 0.7f + fm[c][2].bp (x) * 0.45f) * 1.6f;
            case FAv: default: return x;
        }
    }
};

inline float driveTick (int mode, float x, float amt)
{
    if (amt <= 0.0001f || mode == DrAv) return x;
    switch (mode)
    {
        case DrRor: { const float g = 1.0f + amt * 9.0f; return tanhFast (x * g + amt * 0.15f) / std::sqrt (g) * 1.3f; }
        case DrVik:
        {
            float y = x * (1.0f + amt * 6.0f);
            for (int i = 0; i < 4 && (y > 1.0f || y < -1.0f); ++i) y = y > 1.0f ? 2.0f - y : -2.0f - y;
            return y * 0.8f;
        }
        case DrKross:
        {
            const float levels = std::pow (2.0f, 12.0f - amt * 9.0f);
            return std::round (tanhFast (x * (1.0f + amt * 2.0f)) * levels) / levels;
        }
        case DrLikrikt: { const float y = std::fabs (x) * 2.0f - 0.5f; return lerpf (x, y, amt); }
        default: return x;
    }
}

inline float warpPhase (int mode, float ph, float amt)
{
    switch (mode)
    {
        case WarpBoj:
        {
            const float k = 0.5f - 0.48f * amt;
            return ph < k ? ph * 0.5f / k : 0.5f + (ph - k) * 0.5f / (1.0f - k);
        }
        case WarpSpegel: { const float m = ph < 0.5f ? 2.0f * ph : 2.0f - 2.0f * ph; return lerpf (ph, m * 0.999f, amt); }
        case WarpSynk: { const float r = 1.0f + amt * 7.0f; const float p = ph * r; return p - std::floor (p); }
        case WarpKvant: { const float steps = std::pow (2.0f, 1.0f + (1.0f - amt) * 9.0f); return std::floor (ph * steps) / steps; }
        default: return ph;
    }
}

// polyBLEP: jämnar ut ett tvärt hopp (hard sync) så att det inte sprider falska toner.
inline float polyBlep (float t, float dt)
{
    if (t < dt) { t /= dt; return t + t - t * t - 1.0f; }
    if (t > 1.0f - dt) { t = (t - 1.0f) / dt; return t * t + t + t + 1.0f; }
    return 0.0f;
}
// SYNK-hoppet vid huvudvågens omstart: skillnaden mellan värdet efter och före hoppet.
inline float synkJump (const Table& T, float pos, int lvl, float amt, float off)
{
    const float r = 1.0f + amt * 7.0f;
    auto w = [] (float x) { return x - std::floor (x); };
    return readTable (T, pos, lvl, w (off)) - readTable (T, pos, lvl, w (r - std::floor (r) + off));
}

// ------------------------------------------------------------ rösten
struct Voice
{
    int note = -1;
    float vel = 0, rnd = 0;
    bool held = false, sustained = false;
    int64_t age = 0;
    float curNote = 60, targetNote = 60;
    Env amp, env2, env3;
    float lfoPh[2] {}, lfoHold[2] {}, lfoPrev[2] {};
    uint32_t lfoRnd[2] { 1, 2 };
    double ph[2][kMaxUnison] {};
    double navPh = 0;
    Filter f1, f2;
    OnePole noiseLp, noiseHp;
    Rng nz { 7 };
    float lastB = 0;
    // kontrollvärden (räknas om var 32:a sampel)
    float mod[kNumDst] {};
    bool active() const { return amp.active(); }
};

// ------------------------------------------------------------ syntheten
class Synth
{
public:
    static constexpr int kCtrl = 32;           // kontrollblock i översamplade sampel

    void prepare (double sampleRate, int maxBlock)
    {
        sr = (float) sampleRate;
        osr = sr * 2.0f;
        bank = TableBank::get();
        os = std::make_unique<juce::dsp::Oversampling<float>> (2, 1, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, false);
        os->initProcessing ((size_t) maxBlock);
        upIn.setSize (2, maxBlock);
        for (auto& v : voices)
        {
            v.amp.sr = v.env2.sr = v.env3.sr = osr;
            v.f1.prepare (osr); v.f2.prepare (osr);
            v.noiseLp.setCutoff (6000.0f, osr); v.noiseHp.setCutoff (300.0f, osr);
            v.amp.kill(); v.env2.kill(); v.env3.kill(); v.note = -1;
        }
        chL.prepare ((int) (sr * 0.05f)); chR.prepare ((int) (sr * 0.05f));
        dlL.prepare ((int) (sr * 4.2f)); dlR.prepare ((int) (sr * 4.2f));
        for (int i = 0; i < 8; ++i) rv[i].prepare ((int) (sr * 0.2f));
        rvPre.prepare ((int) (sr * 0.1f));
        dlLp[0].reset(); dlLp[1].reset(); dlHp[0].reset(); dlHp[1].reset();
        limiter.prepare (sr, -0.3f);
        tapeD[0].prepare (sr); tapeD[1].prepare (sr);
        stack.ensureStorageAllocated (128);   // ingen allokering i ljudtråden
        chLfo = 0;
        globalLfoPh[0] = globalLfoPh[1] = 0;
        stepVal = 0;
        prepared = true;
    }

    static constexpr int latency() { return Limiter::latency(); }

    // ---- MIDI
    void noteOn (const Params& p, int note, float velocity)
    {
        stack.removeAllInstancesOf (note); stack.add (note);
        if (p.voiceMode != VmPoly)
        {
            auto& v = voices[0];
            const bool legato = p.voiceMode == VmLegato && v.held && v.amp.active();
            startVoice (p, v, note, velocity, legato, true);
            return;
        }
        // samma ton igen: återanvänd rösten
        Voice* chosen = nullptr;
        const int poly = juce::jlimit (1, kMaxVoices, p.poly);
        for (int i = 0; i < poly; ++i) if (voices[i].note == note && voices[i].active()) { chosen = &voices[i]; break; }
        if (! chosen) for (int i = 0; i < poly; ++i) if (! voices[i].active()) { chosen = &voices[i]; break; }
        if (! chosen)   // stjäl: helst en släppt röst, annars den äldsta
        {
            for (int i = 0; i < poly; ++i) if (! voices[i].held && (chosen == nullptr || voices[i].age < chosen->age)) chosen = &voices[i];
            if (! chosen) for (int i = 0; i < poly; ++i) if (chosen == nullptr || voices[i].age < chosen->age) chosen = &voices[i];
        }
        startVoice (p, *chosen, note, velocity, false, p.glide > 0.0f);
    }
    void noteOff (const Params& p, int note)
    {
        stack.removeAllInstancesOf (note);
        if (p.voiceMode != VmPoly)
        {
            auto& v = voices[0];
            if (v.note != note) return;
            if (! stack.isEmpty()) { startVoice (p, v, stack.getLast(), v.vel, p.voiceMode == VmLegato, true); return; }
            release (v);
            return;
        }
        for (auto& v : voices) if (v.note == note && v.held) release (v);
    }
    void sustain (bool on)
    {
        sustainOn = on;
        if (! on) for (auto& v : voices) if (v.sustained) { v.sustained = false; v.amp.noteOff(); v.env2.noteOff(); v.env3.noteOff(); }
    }
    void allOff() { for (auto& v : voices) { v.amp.kill(); v.env2.kill(); v.env3.kill(); v.held = false; v.note = -1; } stack.clear(); }

    float bend = 0, modWheel = 0, pressure = 0;
    float tonOff = 0;   // ÖVERVARV: halvtoner uppåt för alla röster
    std::atomic<float> meter { 0 };
    std::atomic<int> activeVoices { 0 };
    std::atomic<float> stepNow { 0 };
    std::atomic<int> stepIndex { 0 };

    // ---- ljud
    void process (const Params& p, double bpm, double ppq, juce::AudioBuffer<float>& out, int start, int n)
    {
        if (! prepared) return;
        upIn.clear (0, n);
        juce::dsp::AudioBlock<float> inBlock (upIn.getArrayOfWritePointers(), 2, (size_t) n);
        auto upBlock = os->processSamplesUp (inBlock);
        const int on = (int) upBlock.getNumSamples();
        float* L = upBlock.getChannelPointer (0);
        float* R = upBlock.getChannelPointer (1);
        std::fill (L, L + on, 0.0f); std::fill (R, R + on, 0.0f);

        // globala modkällor: STEGVERK och fria LFO:er följer låtens position
        const double beatsPerOs = bpm / 60.0 / osr;
        float gsrc[kNumSrc] {};
        gsrc[SrcModhjul] = modWheel; gsrc[SrcTryck] = pressure;
        for (int m = 0; m < kMacros; ++m) gsrc[SrcMakro1 + m] = p.macro[m];
        gsrc[SrcVarvtal] = p.varv;
        {
            const double sb = stepBeats (p.stepRate);
            const int len = juce::jlimit (1, kSteps, p.stepLen);
            const int idx = (int) (((int64_t) std::floor (ppq / sb)) % len + len) % len;
            const float target = p.steps[idx];
            const float coef = p.stepGlide <= 0.001f ? 1.0f : 1.0f - std::exp (-(float) n / (sr * (0.002f + p.stepGlide * (float) sb * 60.0f / (float) bpm)));
            stepVal += (target - stepVal) * coef;
            gsrc[SrcSteg] = stepVal;
            stepNow.store (stepVal); stepIndex.store (idx);
        }
        for (int l = 0; l < 2; ++l)
        {
            const auto& lp = p.lfo[l];
            const double beats = syncBeats (lp.sync);
            if (beats > 0) globalLfoPh[l] = (float) std::fmod (ppq / beats, 1.0);
            else { globalLfoPh[l] += lp.rate * (float) n / sr; globalLfoPh[l] -= std::floor (globalLfoPh[l]); }
            const bool wrapped = globalLfoPh[l] < lastGlobalPh[l];
            lastGlobalPh[l] = globalLfoPh[l];
            gsrc[SrcLfo1 + l] = lfoShape (lp.shape, globalLfoPh[l], gHold[l], gPrev[l], gRnd[l], wrapped);
        }

        int count = 0;
        const auto& bankRef = *bank;
        for (auto& v : voices)
        {
            if (! v.active()) continue;
            ++count;
            renderVoice (p, v, bankRef, gsrc, bpm, ppq, L, R, on);
        }
        activeVoices.store (count);

        os->processSamplesDown (inBlock);
        const float* dL = upIn.getReadPointer (0);
        const float* dR = upIn.getReadPointer (1);

        // globala destinationer (bara globala källor)
        float gdst[kNumDst] {};
        for (const auto& s : p.slots)
            if (s.src != SrcAv && s.dst >= DstChorus && isGlobalSrc (s.src, p)) gdst[s.dst] += gsrc[s.src] * s.amt;
        const float chMix = clampf (p.chMix + gdst[DstChorus], 0, 1), dlMix = clampf (p.dlMix + gdst[DstDelay], 0, 1), rvMix = clampf (p.rvMix + gdst[DstReverb], 0, 1);
        const float dlT = (float) (delayBeats (p.dlTime) * 60.0 / bpm * sr);
        const float dlTone = 600.0f * std::pow (25.0f, p.dlTone);
        dlLp[0].set (dlTone, 0.7f, sr); dlLp[1].set (dlTone, 0.7f, sr); dlHp[0].set (120.0f, 0.7f, sr); dlHp[1].set (120.0f, 0.7f, sr);
        static const float rvMs[8] = { 31.3f, 37.9f, 41.1f, 47.3f, 53.7f, 59.1f, 67.3f, 73.9f };
        float rvLen[8];
        for (int i = 0; i < 8; ++i) rvLen[i] = std::min ((float) rv[i].mask - 4.0f, sr * rvMs[i] * 0.001f * (0.5f + 1.5f * p.rvSize));
        const float rvFb = 0.55f + 0.42f * p.rvSize, rvD = 0.1f + 0.8f * p.rvDamp;

        float pk = 0;
        for (int i = 0; i < n; ++i)
        {
            float l = dL[i], r = dR[i];
            // CHORUS: två modulerade fördröjningar i kvadratur
            if (chMix > 0.001f)
            {
                chLfo += p.chRate * 2.0f / sr; if (chLfo >= 1.0f) chLfo -= 1.0f;
                const float m1 = std::sin (kTwoPi * chLfo), m2 = std::cos (kTwoPi * chLfo);
                chL.push (l); chR.push (r);
                const float base = sr * 0.012f, depth = sr * 0.006f * p.chDepth;
                const float cl = chL.read (base + depth * m1), cr = chR.read (base + depth * m2);
                l = lerpf (l, (l + cl) * 0.75f, chMix); r = lerpf (r, (r + cr) * 0.75f, chMix);
            }
            // DELAY: ping-pong med filter och band i återkopplingen
            if (dlMix > 0.001f || dlActive > 0)
            {
                const float a = dlL.read (dlT), b = dlR.read (dlT);
                float fa = tapeD[0].tick (dlHp[0].hp (dlLp[0].lp (a)), 0.3f), fb = tapeD[1].tick (dlHp[1].hp (dlLp[1].lp (b)), 0.3f);
                const float inMono = (l + r) * 0.5f;
                if (p.pingpong) { dlL.push (inMono * dlMix + fb * p.dlFb); dlR.push (fa * p.dlFb); }
                else { dlL.push (l * dlMix + fa * p.dlFb); dlR.push (r * dlMix + fb * p.dlFb); }
                l += a; r += b;
                dlActive = (std::fabs (a) + std::fabs (b) > 1.0e-5f || dlMix > 0.001f) ? (int) sr : dlActive - 1;
            }
            // REVERB: 8-linjers FDN
            if (rvMix > 0.001f || rvActive > 0)
            {
                rvPre.push ((l + r) * 0.5f * rvMix);
                const float x = rvPre.read (sr * 0.012f);
                float o[8], sum = 0;
                for (int k = 0; k < 8; ++k) { o[k] = rv[k].read (rvLen[k]); sum += o[k]; }
                sum *= 0.25f;
                for (int k = 0; k < 8; ++k)
                {
                    rvZ[k] += (1.0f - rvD) * ((o[k] - sum) - rvZ[k]);
                    rv[k].push ((k & 1 ? x : -x) * 0.5f + rvZ[k] * rvFb);
                }
                const float wl = (o[0] + o[2] + o[4] + o[6]) * 0.35f, wr = (o[1] + o[3] + o[5] + o[7]) * 0.35f;
                l += wl; r += wr;
                rvActive = (std::fabs (wl) + std::fabs (wr) > 1.0e-5f || rvMix > 0.001f) ? (int) sr * 2 : rvActive - 1;
            }
            // BREDD
            const float mid = (l + r) * 0.5f, side = (l - r) * 0.5f * p.width;
            l = (mid + side) * p.master; r = (mid - side) * p.master;
            limiter.tick (l, r);
            out.getWritePointer (0)[start + i] = l;
            if (out.getNumChannels() > 1) out.getWritePointer (1)[start + i] = r;
            pk = std::max (pk, std::max (std::fabs (l), std::fabs (r)));
        }
        meter.store (std::max (pk, meter.load() * 0.9f));
    }

private:
    bool isGlobalSrc (int s, const Params& p) const
    {
        if (s == SrcModhjul || s == SrcTryck || s == SrcSteg || s >= SrcMakro1) return true;   // makron och VARVTAL
        if (s == SrcLfo1 || s == SrcLfo2) return ! p.lfo[s - SrcLfo1].retrig;
        return false;
    }

    void startVoice (const Params& p, Voice& v, int note, float velocity, bool legato, bool glide)
    {
        const bool wasActive = v.active();
        v.note = note; v.vel = velocity; v.held = true; v.sustained = false; v.age = ++ageCounter;
        v.targetNote = (float) note;
        if (! glide || ! wasActive || p.glide <= 0.0f) v.curNote = (float) note;
        if (! legato)
        {
            v.rnd = hashFloat (hash32 ((uint32_t) ageCounter * 2654435761u)) * 2.0f - 1.0f;
            if (! wasActive)
            {
                // unisonrösterna startar på olika fas för bredd
                for (int o = 0; o < 2; ++o)
                    for (int u = 0; u < kMaxUnison; ++u) v.ph[o][u] = p.osc[o].unison > 1 ? hashFloat (hash32 ((uint32_t) (ageCounter * 31 + o * 7 + u))) : 0.0;
                v.navPh = 0; v.lastB = 0;
                v.f1.reset(); v.f2.reset();
            }
            for (int l = 0; l < 2; ++l) if (p.lfo[l].retrig) { v.lfoPh[l] = 0; v.lfoRnd[l] = hash32 ((uint32_t) ageCounter + (uint32_t) l); }
        }
        v.amp.noteOn (legato); v.env2.noteOn (legato); v.env3.noteOn (legato);
    }

    void release (Voice& v)
    {
        v.held = false;
        if (sustainOn) { v.sustained = true; return; }
        v.amp.noteOff(); v.env2.noteOff(); v.env3.noteOff();
    }

    void renderVoice (const Params& p, Voice& v, const TableBank& bk, const float* gsrc, double bpm, double ppq, float* L, float* R, int on)
    {
        const float glideCoef = p.glide <= 0.0f ? 1.0f : 1.0f - std::exp (-(float) kCtrl / (osr * (0.005f + p.glide * 1.5f)));
        float noiseCol = p.noiseColour;
        v.noiseLp.setCutoff (300.0f + 18000.0f * noiseCol * noiseCol, osr);
        for (int s0 = 0; s0 < on; s0 += kCtrl)
        {
            const int m = std::min (kCtrl, on - s0);
            // ---- källor
            float src[kNumSrc];
            for (int i = 0; i < kNumSrc; ++i) src[i] = gsrc[i];
            src[SrcEnv2] = v.env2.tick (p.env2, m);
            src[SrcEnv3] = v.env3.tick (p.env3, m);
            src[SrcVel] = v.vel;
            src[SrcKey] = (v.curNote - 60.0f) / 48.0f;
            src[SrcSlump] = v.rnd;
            src[SrcAmp] = v.amp.v;
            for (int l = 0; l < 2; ++l)
            {
                if (! p.lfo[l].retrig) continue;
                const double beats = syncBeats (p.lfo[l].sync);
                const float rateMul = std::pow (2.0f, v.mod[DstLfo1Hast + l] * 3.0f);
                const float hz = beats > 0 ? (float) (bpm / 60.0 / beats) : p.lfo[l].rate;
                v.lfoPh[l] += hz * rateMul * (float) m / osr;
                const bool wrapped = v.lfoPh[l] >= 1.0f;
                v.lfoPh[l] -= std::floor (v.lfoPh[l]);
                src[SrcLfo1 + l] = lfoShape (p.lfo[l].shape, v.lfoPh[l], v.lfoHold[l], v.lfoPrev[l], v.lfoRnd[l], wrapped);
            }
            // ---- matrisen
            float d[kNumDst] {};
            for (const auto& s : p.slots) if (s.src != SrcAv && s.dst != DstAv && s.amt != 0.0f) d[s.dst] += src[s.src] * s.amt;
            std::copy (d, d + kNumDst, v.mod);

            // ---- tonhöjd
            v.curNote += (v.targetNote - v.curNote) * glideCoef;
            const float base = v.curNote + bend * (float) p.bendRange + d[DstTonhojd] * 12.0f + tonOff;
            // NAV och B→A räknas först: deras sidband styr vilken tabellnivå som får användas
            const float navHz = midiToHz (base) * clampf (p.navRatio * std::pow (2.0f, d[DstNavKvot] * 2.0f), 0.25f, 16.0f);
            const float navInc = navHz / osr;
            const float navAmt = clampf (1.0f + d[DstNavMangd], 0.0f, 2.0f);
            float pmA = p.navA * p.navA * 2.5f * navAmt, pmB = p.navB * p.navB * 2.5f * navAmt;
            const float bToA = clampf (p.bToA + d[DstBtillA], 0.0f, 1.0f);
            float bpm2 = bToA * bToA * 2.0f;
            float incs[2][kMaxUnison]; float pans[2][kMaxUnison][2]; int nU[2]; int lvl[2]; float pos[2], wamt[2], olev[2], topHz[2], maxHzFund[2];
            for (int o = 0; o < 2; ++o)
            {
                const auto& op = p.osc[o];
                const int dTon = o == 0 ? DstATon : DstBTon;
                const float note = base + (float) (op.oct * 12 + op.semi) + op.fine * 0.01f + d[dTon] * 24.0f;
                nU[o] = juce::jlimit (1, kMaxUnison, op.unison);
                const float det = clampf (op.detune + d[DstDetune], 0.0f, 1.0f);
                float maxHz = 1.0f;
                for (int u = 0; u < nU[o]; ++u)
                {
                    const float x = nU[o] == 1 ? 0.0f : (float) u / (float) (nU[o] - 1) * 2.0f - 1.0f;
                    // detune med lite ojämn fördelning (låter levande, inte maskinellt)
                    const float cents = x * det * det * 60.0f * (1.0f + 0.13f * std::sin ((float) u * 2.3f));
                    const float hz = midiToHz (note + cents * 0.01f);
                    incs[o][u] = hz / osr;
                    maxHz = std::max (maxHz, hz);
                    const float pan = 0.5f + 0.5f * x * op.spread;
                    const float g = 1.0f / std::sqrt ((float) nU[o]);
                    pans[o][u][0] = std::cos (pan * kPi * 0.5f) * g; pans[o][u][1] = std::sin (pan * kPi * 0.5f) * g;
                }
                pos[o] = clampf (op.pos + d[o == 0 ? DstAPos : DstBPos], 0.0f, 1.0f);
                wamt[o] = clampf (op.warpAmt + d[o == 0 ? DstAVrid : DstBVrid], 0.0f, 1.0f);
                topHz[o] = maxHz * warpSpread (op.warp, wamt[o]);
                maxHzFund[o] = maxHz;
                olev[o] = clampf (op.level + d[o == 0 ? DstANiva : DstBNiva], 0.0f, 1.0f);
            }
            // FM utan vikning: FM-sidbanden (Carson) måste rymmas under Nyquist. Högt upp tonas
            // FM-djupet mjukt ner i stället för att vika ner som falska toner, och tabellnivån
            // väljs så att övertonerna plus sidbanden får plats.
            {
                // Gränsen är UTGÅNGENS Nyquist, inte den översamplade: allt över ~22 kHz hörs inte
                // ändå, och nedräkningsfiltret släpper igenom lite av det som falska toner.
                const float ny = sr * 0.46f;
                auto capIndex = [&] (float pmCycles, float carrierHz, float modHz)
                {
                    if (pmCycles <= 0.0f || modHz <= 0.0f) return pmCycles;
                    const float maxI = std::max (0.0f, (ny - carrierHz) / modHz - 1.0f);   // radianer
                    return std::min (pmCycles, maxI / kTwoPi);
                };
                // När en vågtabell fasmoduleras får överton h ett FM-djup som är h gånger större än
                // grundtonens. Varje överton breddas alltså med h·I·fm, och tabellnivån väljs efter det.
                const float lim = sr * 1.0222f;   // levelForBand räknar 45 % av detta = ~22 kHz
                pmB = capIndex (pmB, topHz[1], navHz);
                const float iB = kTwoPi * pmB;
                lvl[1] = levelForBand (topHz[1] + iB * navHz * (topHz[1] / std::max (1.0f, maxHzFund[1])),
                                       pmB > 0.0f ? navHz : 0.0f, lim);
                pmA = capIndex (pmA, topHz[0], navHz);
                const float bHz = maxHzFund[1] * 2.0f;                  // B:s grundton + lite övertoner som modulator
                bpm2 = capIndex (bpm2, topHz[0], bHz);
                const float iA = kTwoPi * pmA, iBA = kTwoPi * bpm2;
                const float spreadA = topHz[0] / std::max (1.0f, maxHzFund[0]);   // VRID-breddning
                lvl[0] = levelForBand (topHz[0] + spreadA * (iA * navHz + iBA * bHz),
                                       (pmA > 0.0f ? navHz : 0.0f) + (bpm2 > 0.0f ? bHz : 0.0f), lim);
            }
            const float noise = clampf (p.noise + d[DstBrus], 0.0f, 1.0f);

            // ---- filter
            const float keyOff = (v.curNote - 60.0f) / 12.0f;
            for (int k = 0; k < 2; ++k)
            {
                const auto& fp = p.filt[k];
                const float baseHz = 20.0f * std::pow (1000.0f, fp.cutoff);
                const float oct = fp.env * src[SrcEnv2] * 6.0f + keyOff * fp.key + d[k == 0 ? DstF1Cut : DstF2Cut] * 5.0f;
                const float hz = baseHz * std::pow (2.0f, oct);
                (k == 0 ? v.f1 : v.f2).set (fp.type, hz, clampf (fp.res + d[k == 0 ? DstF1Res : DstF2Res], 0.0f, 1.0f));
            }
            const float drive = clampf (p.drive + d[DstDriv], 0.0f, 1.0f);
            const float pan = clampf (0.5f + d[DstPan] * 0.5f, 0.0f, 1.0f);
            const float panL = std::cos (pan * kPi * 0.5f) * 1.414f, panR = std::sin (pan * kPi * 0.5f) * 1.414f;
            const float velGain = 1.0f - p.velSens + p.velSens * v.vel;
            const float vol = p.level * velGain * clampf (1.0f + d[DstVolym], 0.0f, 2.0f);
            const Table& TA = bk.table (p.osc[0].table);
            const Table& TB = bk.table (p.osc[1].table);

            for (int i = s0; i < s0 + m; ++i)
            {
                // NAV: sinusmodulator för fasmodulering
                v.navPh += navInc; if (v.navPh >= 1.0) v.navPh -= 1.0;
                const float nav = std::sin (kTwoPi * (float) v.navPh);
                float l = 0, r = 0, bm = 0;
                // KAMMARE B först (den kan modulera A)
                if (olev[1] > 0.0005f || bToA > 0.0f)
                {
                    const auto& op = p.osc[1];
                    for (int u = 0; u < nU[1]; ++u)
                    {
                        double& ph = v.ph[1][u];
                        ph += incs[1][u]; if (ph >= 1.0) ph -= 1.0;
                        float pw = warpPhase (op.warp, (float) ph, wamt[1]) + nav * pmB;
                        pw -= std::floor (pw);
                        float s = readTable (TB, pos[1], lvl[1], pw);
                        if (op.warp == WarpSynk)
                        {
                            const float dt = (float) incs[1][u], pf = (float) ph;
                            if (pf < dt || pf > 1.0f - dt) s += 0.5f * synkJump (TB, pos[1], lvl[1], wamt[1], nav * pmB) * polyBlep (pf, dt);
                        }
                        bm += s;
                        l += s * pans[1][u][0] * olev[1]; r += s * pans[1][u][1] * olev[1];
                    }
                    bm /= (float) nU[1];
                }
                if (olev[0] > 0.0005f)
                {
                    const auto& op = p.osc[0];
                    for (int u = 0; u < nU[0]; ++u)
                    {
                        double& ph = v.ph[0][u];
                        ph += incs[0][u]; if (ph >= 1.0) ph -= 1.0;
                        float pw = warpPhase (op.warp, (float) ph, wamt[0]) + nav * pmA + v.lastB * bpm2;
                        pw -= std::floor (pw);
                        float s = readTable (TA, pos[0], lvl[0], pw);
                        if (op.warp == WarpSynk)
                        {
                            const float dt = (float) incs[0][u], pf = (float) ph;
                            if (pf < dt || pf > 1.0f - dt) s += 0.5f * synkJump (TA, pos[0], lvl[0], wamt[0], nav * pmA + v.lastB * bpm2) * polyBlep (pf, dt);
                        }
                        l += s * pans[0][u][0] * olev[0]; r += s * pans[0][u][1] * olev[0];
                    }
                }
                v.lastB = bm;
                if (noise > 0.0005f)
                {
                    const float wn = v.nz.bi();
                    const float c = v.noiseHp.hp (v.noiseLp.lp (wn)) * noise * 0.5f;
                    l += c; r += c;
                }
                // filter
                float yl, yr;
                if (p.route == 0) { yl = v.f2.tick (0, v.f1.tick (0, l)); yr = v.f2.tick (1, v.f1.tick (1, r)); }
                else { yl = 0.5f * (v.f1.tick (0, l) + v.f2.tick (0, l)); yr = 0.5f * (v.f1.tick (1, r) + v.f2.tick (1, r)); }
                yl = driveTick (p.driveMode, yl, drive); yr = driveTick (p.driveMode, yr, drive);
                const float a = v.amp.tick (p.amp) * vol;
                L[i] += yl * a * panL; R[i] += yr * a * panR;
            }
            if (! v.amp.active()) { v.note = -1; v.held = false; return; }
        }
    }

    float sr = 48000, osr = 96000;
    bool prepared = false;
    std::shared_ptr<const TableBank> bank;
    std::unique_ptr<juce::dsp::Oversampling<float>> os;
    juce::AudioBuffer<float> upIn;
    std::array<Voice, kMaxVoices> voices;
    juce::Array<int> stack;
    bool sustainOn = false;
    int64_t ageCounter = 0;
    float globalLfoPh[2] {}, lastGlobalPh[2] {}, gHold[2] {}, gPrev[2] {};
    uint32_t gRnd[2] { 11, 22 };
    float stepVal = 0;

    DelayLine chL, chR, dlL, dlR, rv[8], rvPre;
    float chLfo = 0, rvZ[8] {};
    Svf dlLp[2], dlHp[2];
    Tape tapeD[2];
    int dlActive = 0, rvActive = 0;
    Limiter limiter;
};
} // namespace tb
