#pragma once

#include "Dsp.h"
#include <array>

// VALV: ljudmotorn. Åtta röster, två oscillatorer, sub, brus, filter, två kuvert, LFO och glid.
// Rösterna räknas i 2x oversampling. Efter det: driv, eko med tak, rum och SÄKERHETSVENTILEN.
// Allt i ljudtråden är förallokerat.
namespace valv
{
inline float mtof (float m) noexcept { return 440.0f * std::exp2 ((m - 69.0f) / 12.0f); }

//==============================================================================
struct Params
{
    // OSC
    float waveA = 0.0f, skewA = 0.0f; int octA = 0;
    float levelB = 0.0f, waveB = 0.0f, semiB = 0.0f, fineB = 0.0f;
    float sub = 0.0f, noise = 0.0f, fm = 0.0f, fold = 0.0f, spread = 0.0f;
    // FILTER
    int fmode = 0; float cutoff = 2000.0f, reso = 0.2f, fenv = 0.4f, fkey = 0.3f, fdrive = 0.2f, accent = 0.4f;
    // KUVERT (sekunder, sustain 0..1)
    float fa = 0.002f, fd = 0.3f, fs = 0.0f, fr = 0.2f;
    float aa = 0.002f, ad = 0.4f, as = 0.8f, ar = 0.15f;
    // LFO
    int lfoWave = 0; float lfoHz = 2.0f, lfoCut = 0.0f, lfoPitch = 0.0f, lfoAmp = 0.0f;
    // SPEL
    int playMode = 0; float glide = 0.0f;
    // EFFEKT
    float drive = 0.0f, ekoSec = 0.375f, ekoFb = 0.3f, ekoTone = 0.5f, ekoMix = 0.0f, rumSize = 0.5f, rumMix = 0.0f, gain = 1.0f;
    // från MIDI
    float modWheel = 0.0f, bend = 0.0f; // bend i halvtoner
};

enum PlayMode { Poly, Mono, Legato };

//==============================================================================
// Kuvert: linjär attack, exponentiell decay mot sustain och exponentiell release.
struct Env
{
    enum Stage { Idle, Attack, Decay, Release };
    Stage st = Idle;
    float v = 0.0f, aInc = 1.0f, dCoef = 0.0f, rCoef = 0.0f, sus = 0.0f;

    void set (float a, float d, float s, float r, float fs) noexcept
    {
        aInc = 1.0f / (juce::jmax (0.0005f, a) * fs);
        dCoef = std::exp (-3.0f / (juce::jmax (0.003f, d) * fs));
        rCoef = std::exp (-3.0f / (juce::jmax (0.004f, r) * fs));
        sus = juce::jlimit (0.0f, 1.0f, s);
    }
    void gate (bool hardRestart) noexcept { if (hardRestart) v = 0.0f; st = Attack; }
    void release() noexcept { if (st != Idle) st = Release; }
    void kill() noexcept { st = Idle; v = 0.0f; }

    float next() noexcept
    {
        switch (st)
        {
            case Attack:  v += aInc; if (v >= 1.0f) { v = 1.0f; st = Decay; } break;
            case Decay:   v = sus + (v - sus) * dCoef; break;
            case Release: v *= rCoef; if (v < 0.0002f) kill(); break;
            case Idle:    break;
        }
        return v;
    }
};

//==============================================================================
struct Voice
{
    Osc oscA, oscB, oscSub;
    Ladder lad;
    Env fenv, aenv;
    int note = -1;
    float vel = 1.0f, pitch = 60.0f, target = 60.0f, panL = 1.0f, panR = 1.0f, detune = 0.0f;
    bool accent = false, held = false, sustained = false;
    juce::uint32 age = 0, noiseState = 1;
    float lastB = 0.0f;

    bool active() const noexcept { return aenv.st != Env::Idle; }

    void start (int n, float velocity, float fromPitch, bool retrigger, juce::uint32 stamp) noexcept
    {
        note = n; target = (float) n;
        pitch = fromPitch >= 0.0f ? fromPitch : (float) n;
        vel = velocity;
        accent = velocity >= 0.79f; // anslag 100 eller mer
        held = true; sustained = false; age = stamp;
        if (retrigger || ! active())
        {
            const bool wasSilent = ! active();
            if (wasSilent) { oscA.reset (0.0f); oscB.reset (0.25f); oscSub.reset (0.0f); lad.reset(); }
            fenv.gate (true);
            aenv.gate (wasSilent);
        }
    }

    void glideTo (int n) noexcept { note = n; target = (float) n; held = true; }
    void release() noexcept { held = false; fenv.release(); aenv.release(); }

    float white() noexcept
    {
        noiseState ^= noiseState << 13; noiseState ^= noiseState >> 17; noiseState ^= noiseState << 5;
        return (float) (juce::int32) noiseState * (1.0f / 2147483648.0f);
    }

    // Lägger till i L/R (oversamplad takt). lfo = förräknad LFO, en per sampel.
    void render (float* L, float* R, int start, int end, const Params& p, const float* lfo, float fs, float glideCoef) noexcept
    {
        const auto mode = (Ladder::Mode) juce::jlimit (0, 2, p.fmode);
        const float accAmt = accent ? p.accent : 0.0f;
        const float k = juce::jmin (3.75f, p.reso * 3.55f + accAmt * 0.25f);    // aldrig hela vägen till skrik
        const float drive = 1.0f + p.fdrive * 4.0f;
        // polyspel får mer luft, så att ackord inte trycker ner i säkerhetsventilen
        const float velAmp = (0.55f + 0.45f * vel) * (1.0f + 0.25f * accAmt) * (p.playMode == Poly ? 0.55f : 1.0f);
        const float envOct = p.fenv * 7.0f * (1.0f + accAmt * 0.8f) * (0.75f + 0.25f * vel);
        const float keyOct = p.fkey * ((float) note - 60.0f) / 12.0f;
        const float lfoCut = (p.lfoCut + p.modWheel * 0.5f) * 3.0f;
        const float semiB = p.semiB + p.fineB * 0.01f + detune * p.spread * 0.12f;
        const float levelA = 1.0f - 0.45f * p.levelB;

        for (int i = start; i < end; ++i)
        {
            if (! active()) break;
            pitch += (target - pitch) * glideCoef;
            const float l = lfo[i];
            const float basePitch = pitch + p.bend + 12.0f * (float) p.octA + l * p.lfoPitch * 1.0f;

            const float fB = mtof (basePitch + semiB);
            const float b = oscB.next (juce::jmin (0.45f, fB / fs), p.waveB);
            const float fA = mtof (basePitch) * (1.0f + p.fm * 2.5f * lastB);
            lastB = b;
            const float a = oscA.next (juce::jlimit (0.0f, 0.45f, std::abs (fA) / fs), p.waveA, p.skewA);
            const float sub = oscSub.next (juce::jmin (0.45f, mtof (basePitch - 12.0f) / fs), 1.0f);

            float x = a * levelA + b * p.levelB + sub * p.sub + white() * p.noise * 0.7f;
            x = fold (x * 0.5f, p.fold);

            const float fe = fenv.next();
            const float cutoff = p.cutoff * std::exp2 (envOct * fe + keyOct + l * lfoCut);
            float y = lad.process (x, cutoff, k, drive, mode, fs);

            const float amp = aenv.next() * velAmp * (1.0f - p.lfoAmp * 0.5f * (1.0f - l));
            y *= amp;
            L[i] += y * panL;
            R[i] += y * panR;
        }
    }
};

//==============================================================================
class Engine
{
public:
    static constexpr int kVoices = 8;

    void prepare (double sampleRate, int maxBlock)
    {
        sr = sampleRate;
        os = std::make_unique<juce::dsp::Oversampling<float>> (2, 1, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, false);
        os->initProcessing ((size_t) maxBlock);
        lfoBuf.assign ((size_t) maxBlock * 2 + 16, 0.0f);
        for (int i = 0; i < kVoices; ++i)
        {
            auto& v = voices[(size_t) i];
            v.noiseState = 0x9e3779b9u * (juce::uint32) (i + 1);
            v.detune = (i % 2 == 0 ? 1.0f : -1.0f) * (0.4f + 0.6f * (float) (i / 2) / 3.0f);
            v.aenv.kill(); v.fenv.kill();
        }
        delay.prepare (sr);
        reverb.setSampleRate (sr);
        reverb.reset();
        valve.prepare (sr);
        for (auto& d : dc) { d.setCutoff (15.0f, sr); d.z = 0.0f; }
        numHeld = 0; sustain = false; lastPitch = -1.0f;
    }

    int getLatency() const { return (int) std::round (os != nullptr ? os->getLatencyInSamples() : 0.0f) + valve.getLatency(); }

    //--------------------------------------------------------------------------
    void noteOn (int n, float velocity, const Params& p)
    {
        pushHeld (n);
        if (p.playMode == Poly)
        {
            auto& v = pickVoice (n);
            const float from = (p.glide > 0.001f && lastPitch >= 0.0f) ? lastPitch : -1.0f;
            setPan (v, p);
            v.start (n, velocity, from, true, ++stamp);
        }
        else
        {
            auto& v = voices[0];
            for (int i = 1; i < kVoices; ++i) voices[(size_t) i].release();
            setPan (v, p);
            const bool playing = v.active() && v.held;
            if (p.playMode == Legato && playing)
                v.glideTo (n);                                // bunden: ingen ny attack, bara glid
            else
                v.start (n, velocity, (playing || p.glide > 0.001f) && lastPitch >= 0.0f ? lastPitch : -1.0f, true, ++stamp);
            if (! playing || p.playMode == Mono) { v.vel = velocity; v.accent = velocity >= 0.79f; }
        }
        lastPitch = (float) n;
    }

    void noteOff (int n, const Params& p)
    {
        popHeld (n);
        if (p.playMode == Poly)
        {
            for (auto& v : voices)
                if (v.held && v.note == n)
                {
                    if (sustain) { v.held = false; v.sustained = true; }
                    else v.release();
                }
            return;
        }
        auto& v = voices[0];
        if (v.note != n) return;
        if (numHeld > 0)
        {
            const int back = held[(size_t) numHeld - 1];        // tillbaka till tangenten som fortfarande hålls
            if (p.playMode == Legato) v.glideTo (back);
            else v.start (back, v.vel, (float) n, true, ++stamp);
            lastPitch = (float) back;
        }
        else if (sustain) { v.held = false; v.sustained = true; }
        else v.release();
    }

    void setSustain (bool on)
    {
        sustain = on;
        if (! on)
            for (auto& v : voices)
                if (v.sustained) { v.sustained = false; v.release(); }
    }

    void allOff()
    {
        for (auto& v : voices) v.release();
        numHeld = 0;
    }

    void panic()
    {
        for (auto& v : voices) { v.aenv.kill(); v.fenv.kill(); }
        numHeld = 0;
        delay.prepare (sr);
        reverb.reset();
    }

    //--------------------------------------------------------------------------
    // Hela blocket: MIDI på rätt sampel, röster i 2x, sedan effekterna.
    void process (juce::AudioBuffer<float>& buffer, const juce::MidiBuffer& midi, const Params& p,
                  const std::function<void (const juce::MidiMessage&)>& onController)
    {
        const int n = buffer.getNumSamples();
        buffer.clear();
        auto* outL = buffer.getWritePointer (0);
        auto* outR = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : outL;

        juce::dsp::AudioBlock<float> block (buffer);
        auto up = os->processSamplesUp (block.getSubsetChannelBlock (0, (size_t) juce::jmin (2, buffer.getNumChannels())));
        const int un = (int) up.getNumSamples();
        auto* uL = up.getChannelPointer (0);
        auto* uR = up.getNumChannels() > 1 ? up.getChannelPointer (1) : uL;
        juce::FloatVectorOperations::clear (uL, un);
        if (uR != uL) juce::FloatVectorOperations::clear (uR, un);

        const float fsUp = (float) sr * 2.0f;
        for (auto& v : voices)
        {
            v.fenv.set (p.fa, p.fd, p.fs, p.fr, fsUp);
            v.aenv.set (p.aa, p.ad, p.as, p.ar, fsUp);
        }
        const float glideCoef = p.glide > 0.001f ? 1.0f - std::exp (-3.0f / (p.glide * fsUp)) : 1.0f;

        // LFO, en gång för alla röster
        const float inc = p.lfoHz / fsUp;
        for (int i = 0; i < un; ++i)
        {
            lfoPhase += inc;
            if (lfoPhase >= 1.0f) { lfoPhase -= 1.0f; snh = lfoRng.nextFloat() * 2.0f - 1.0f; }
            float v = 0.0f;
            switch (p.lfoWave)
            {
                case 0: v = std::sin (lfoPhase * juce::MathConstants<float>::twoPi); break;
                case 1: v = 1.0f - 4.0f * std::abs (lfoPhase - 0.5f); break;
                case 2: v = lfoPhase < 0.5f ? 1.0f : -1.0f; break;
                default: v = snh; break;
            }
            lfoSmooth += (v - lfoSmooth) * 0.02f;  // rundar fyrkant och S&H så att de inte klickar
            lfoBuf[(size_t) i] = lfoSmooth;
        }

        int pos = 0;
        for (const auto meta : midi)
        {
            const int at = juce::jlimit (0, n, meta.samplePosition) * 2;
            renderVoices (uL, uR, pos, at, p, fsUp, glideCoef);
            pos = at;
            const auto m = meta.getMessage();
            if (m.isNoteOn()) noteOn (m.getNoteNumber(), m.getFloatVelocity(), p);
            else if (m.isNoteOff()) noteOff (m.getNoteNumber(), p);
            else if (m.isSustainPedalOn()) setSustain (true);
            else if (m.isSustainPedalOff()) setSustain (false);
            else if (m.isAllNotesOff() || m.isAllSoundOff()) allOff();
            else if (onController) onController (m);
        }
        renderVoices (uL, uR, pos, un, p, fsUp, glideCoef);

        auto downBlock = block.getSubsetChannelBlock (0, (size_t) juce::jmin (2, buffer.getNumChannels()));
        os->processSamplesDown (downBlock);

        // DRIV: mjuk mättnad på hela ljudet
        const float drv = 1.0f + p.drive * 6.0f;
        const float comp = 1.0f / fastTanh (drv * 0.5f) * 0.5f;
        for (int i = 0; i < n; ++i)
        {
            float l = dc[0].hp (outL[i]), r = dc[1].hp (outR[i]);
            if (p.drive > 0.001f) { l = fastTanh (l * drv) * comp; r = fastTanh (r * drv) * comp; }
            outL[i] = l; outR[i] = r;
        }

        // EKO: dub-eko med tak på återkopplingen, så att det aldrig skenar
        if (p.ekoMix > 0.001f)
        {
            float* send = lfoBuf.data(); // återanvänds som sändning, LFO:n är färdig
            for (int i = 0; i < n; ++i) send[i] = 0.5f * (outL[i] + outR[i]);
            delay.process (send, outL, outR, n, p.ekoSec, juce::jmin (0.7f, p.ekoFb), p.ekoTone, 0.12f, p.ekoMix);
        }

        // RUM
        if (p.rumMix > 0.001f)
        {
            juce::Reverb::Parameters rp;
            rp.roomSize = 0.3f + 0.65f * p.rumSize;
            rp.damping = 0.55f;
            rp.wetLevel = p.rumMix * 0.6f;
            rp.dryLevel = 1.0f;
            rp.width = 1.0f;
            reverb.setParameters (rp);
            reverb.processStereo (outL, outR, n);
        }

        for (int i = 0; i < n; ++i) { outL[i] *= p.gain; outR[i] *= p.gain; }
        reduction = valve.process (outL, outR, n);
    }

    float reduction = 0.0f;
    std::array<Voice, kVoices> voices {};

private:
    void renderVoices (float* L, float* R, int start, int end, const Params& p, float fs, float glideCoef)
    {
        if (end <= start) return;
        for (auto& v : voices)
            if (v.active()) v.render (L, R, start, end, p, lfoBuf.data(), fs, glideCoef);
    }

    void setPan (Voice& v, const Params& p)
    {
        const float pan = p.playMode == Poly ? juce::jlimit (-1.0f, 1.0f, v.detune * p.spread * 0.9f) : 0.0f;
        const float a = (pan + 1.0f) * juce::MathConstants<float>::pi * 0.25f;
        v.panL = std::cos (a) * juce::MathConstants<float>::sqrt2;
        v.panR = std::sin (a) * juce::MathConstants<float>::sqrt2;
    }

    Voice& pickVoice (int n)
    {
        for (auto& v : voices) if (v.active() && v.note == n) return v;      // samma tangent: återanvänd
        for (auto& v : voices) if (! v.active()) return v;
        Voice* best = nullptr;                                                // annars: äldsta släppta, sist äldsta
        for (auto& v : voices) if (! v.held && (best == nullptr || v.age < best->age)) best = &v;
        if (best == nullptr) for (auto& v : voices) if (best == nullptr || v.age < best->age) best = &v;
        return *best;
    }

    void pushHeld (int n) { popHeld (n); if (numHeld < (int) held.size()) held[(size_t) numHeld++] = n; }
    void popHeld (int n)
    {
        for (int i = 0; i < numHeld; ++i)
            if (held[(size_t) i] == n)
            {
                for (int j = i; j < numHeld - 1; ++j) held[(size_t) j] = held[(size_t) j + 1];
                --numHeld; return;
            }
    }

    double sr = 44100.0;
    std::unique_ptr<juce::dsp::Oversampling<float>> os;
    std::vector<float> lfoBuf;
    float lfoPhase = 0.0f, lfoSmooth = 0.0f, snh = 0.0f;
    juce::Random lfoRng { 4711 };
    DubDelay delay;
    juce::Reverb reverb;
    SafetyValve valve;
    OnePole dc[2];
    std::array<int, 16> held {};
    int numHeld = 0;
    bool sustain = false;
    float lastPitch = -1.0f;
    juce::uint32 stamp = 0;
};
} // namespace valv
