#pragma once

// TURBIN 2 – VARVTAL och ACKORDMASKINEN.
//
// VARVTAL: en stor ratt som varvar upp hela synten. Positionen, filtret, navet, bredden,
// drivet och lite brus följer med. Den har tröghet, som en riktig turbin: det tar tid att
// varva upp och ner. VARVTAL 0 ändrar ingenting.
//
// ACKORDMASKINEN: en tangent blir ett ackord. Den kan hålla, stöta i takt (dub techno),
// vandra genom en ackordföljd över många takter och spela sig själv.

#include <juce_audio_basics/juce_audio_basics.h>
#include "Synth.h"

namespace tb
{
// ------------------------------------------------------------ VARVTAL
struct Varvtal
{
    float now = 0.0f;

    // target 0..1, trog 0..1 (0,05 s .. 8 s), n sampel vid sr
    void tick (float target, float trog, int n, double sr)
    {
        const float tau = 0.05f * std::pow (160.0f, juce::jlimit (0.0f, 1.0f, trog)) * (target < now ? 0.7f : 1.0f);
        now += (target - now) * (1.0f - std::exp (-(float) n / ((float) sr * tau)));
        if (std::fabs (target - now) < 1.0e-5f) now = target;
    }

    // lägger varvtalet ovanpå ljudet. v = 0 lämnar Params orörda.
    static void apply (Params& P, float v)
    {
        P.varv = v;
        if (v <= 0.0f) return;
        for (auto& o : P.osc)
        {
            o.pos = clampf (o.pos + 0.35f * v, 0.0f, 1.0f);
            o.detune = clampf (o.detune + 0.3f * v, 0.0f, 1.0f);
        }
        P.navA = clampf (P.navA + 0.2f * v, 0.0f, 1.0f);
        P.navB = clampf (P.navB + 0.2f * v, 0.0f, 1.0f);
        for (auto& f : P.filt)
            if (f.type == FLp12 || f.type == FLp24 || f.type == FStege || f.type == FBp || f.type == FFormant)
                f.cutoff = clampf (f.cutoff + 0.28f * v, 0.0f, 1.0f);
        P.drive = clampf (P.drive + 0.3f * v, 0.0f, 1.0f);
        P.noise = clampf (P.noise + 0.06f * v, 0.0f, 1.0f);
        P.width = std::min (2.0f, P.width + 0.3f * v);
        P.master *= 1.0f - 0.15f * v;   // mer drive och FM blir starkare: håll nivån
    }
};

// ------------------------------------------------------------ ACKORDMASKINEN
enum AckTyp { AckAv = 0, AckMoll7, AckMoll9, AckDub, AckMoll11, AckSus2, AckSus4, AckKvint, AckMaj7, kNumAck };
enum AckRytm { RHall = 0, RStab, RDub, RPuls, REuklid, RTakt, kNumRytm };

inline juce::StringArray ackNames()    { return { "AV", "MOLL 7", "MOLL 9", "DUB", "MOLL 11", "SUS 2", "SUS 4", "KVINT", "DUR 7" }; }
inline juce::StringArray rytmNames()   { return { juce::String::fromUTF8 ("HÅLL"), "STAB", "DUB", "PULS", "EUKLID", "TAKT" }; }
inline juce::StringArray vandraNames() { return { "AV", "1 TAKT", "2 TAKTER", "4 TAKTER", "8 TAKTER" }; }

struct AckordParams
{
    int typ = AckAv, rytm = RHall, vandra = 0;
    float sprid = 0.0f, liv = 0.0f;
    bool sjalv = false;
};

class Ackord
{
public:
    static constexpr int kMaxNotes = 6;

    static int intervals (int typ, int* out)
    {
        static const int t[kNumAck][kMaxNotes] = {
            { 0 }, { 0, 3, 7, 10 }, { 0, 3, 7, 10, 14 }, { 0, 7, 10, 15 }, { 0, 3, 7, 10, 17 },
            { 0, 2, 7 }, { 0, 5, 7, 10 }, { 0, 7, 12 }, { 0, 4, 7, 11 } };
        static const int c[kNumAck] = { 1, 4, 5, 4, 5, 3, 4, 3, 4 };
        const int k = juce::jlimit (0, kNumAck - 1, typ);
        for (int i = 0; i < c[k]; ++i) out[i] = t[k][i];
        return c[k];
    }
    static bool hit (int rytm, int step)
    {
        static const uint16_t m[kNumRytm] = {
            0,
            (1 << 2) | (1 << 6) | (1 << 10) | (1 << 14),                   // STAB: offbeat-åttondelar
            (1 << 3) | (1 << 7) | (1 << 10) | (1 << 14),                   // DUB
            0x5555,                                                          // PULS: alla åttondelar
            (1 << 0) | (1 << 3) | (1 << 6) | (1 << 10) | (1 << 13),        // EUKLID 5 av 16
            1 };                                                             // TAKT: en gång per takt
        return (m[juce::jlimit (0, kNumRytm - 1, rytm)] >> (step & 15)) & 1;
    }
    static int vandraBars (int v) { static const int b[] = { 0, 1, 2, 4, 8 }; return b[juce::jlimit (0, 4, v)]; }
    static int progression (int i) { static const int p[8] = { 0, -2, -4, -2, 0, 5, 3, -2 }; return p[((i % 8) + 8) % 8]; }

    void reset() { lastK = -1000000; heldCount = 0; soundCount = 0; offCount = 0; clock = 0; lastSection = -1; noteMask[0] = noteMask[1] = 0; }

    // in: värdens MIDI. out: det synten ska spela. AV = allt släpps igenom orört.
    void process (const AckordParams& a, const juce::MidiBuffer& in, juce::MidiBuffer& out, int n,
                  double ppq, double bpm, double sr, bool playing)
    {
        out.clear();
        const bool on = a.typ != AckAv;
        if (! on)
        {
            if (soundCount > 0) releaseAll (out, 0);
            heldCount = 0; offCount = 0;
            out.addEvents (in, 0, n, 0);
            clock += n;
            publish();
            return;
        }
        const double bps = bpm / 60.0 / sr;   // slag per sampel
        const bool rytm = a.rytm != RHall && playing;
        if (wasPlaying && ! playing) { releaseAll (out, 0); lastK = -1000000; }
        wasPlaying = playing;

        // 1) tangenterna
        for (const auto meta : in)
        {
            const auto m = meta.getMessage();
            const int at = juce::jlimit (0, std::max (0, n - 1), meta.samplePosition);
            if (m.isNoteOn())
            {
                addHeld (m.getNoteNumber());
                lastRoot = m.getNoteNumber(); lastVel = m.getFloatVelocity();
                if (! rytm) startChord (a, out, at, rootNow (a, ppq + at * bps), lastVel, -1);
            }
            else if (m.isNoteOff())
            {
                removeHeld (m.getNoteNumber());
                if (! rytm)
                {
                    if (heldCount > 0) { lastRoot = held[heldCount - 1]; startChord (a, out, at, rootNow (a, ppq + at * bps), lastVel, -1); }
                    else if (! (a.sjalv && playing)) releaseAll (out, at);
                }
            }
            else if (m.isAllNotesOff() || m.isAllSoundOff()) { heldCount = 0; releaseAll (out, at); out.addEvent (m, at); }
            else out.addEvent (m, at);
        }

        // 2) stötar i takt, och VANDRA i HÅLL-läget
        const bool active = heldCount > 0 || (a.sjalv && playing);
        if (playing && active)
        {
            const double end = ppq + n * bps;
            if (rytm)
            {
                if (ppq * 4.0 < (double) lastK - 1.0) lastK = (int64_t) std::floor (ppq * 4.0) - 1;   // hopp bakåt i låten
                for (double k = std::ceil (ppq * 4.0 - 1.0e-6); k / 4.0 < end; k += 1.0)
                {
                    if ((int64_t) k <= lastK) continue;   // samma sextondel får aldrig slå två gånger
                    lastK = (int64_t) k;
                    const int at = juce::jlimit (0, n - 1, (int) std::lround ((k / 4.0 - ppq) / bps));
                    const int step = (int) (((int64_t) k) % 16 + 16) % 16;
                    stepNow.store (step);
                    if (! hit (a.rytm, step)) continue;
                    const double gateBeats = a.rytm == RTakt ? 3.75 : 0.2;
                    startChord (a, out, at, rootNow (a, k / 4.0), heldCount > 0 ? lastVel : 0.8f, (int64_t) (gateBeats / bps));
                }
            }
            else if (a.vandra > 0)
            {
                if (soundCount == 0 && a.sjalv && heldCount == 0) startChord (a, out, 0, rootNow (a, ppq), 0.8f, -1);
                const int sec = section (a, end);
                if (sec != lastSection && lastSection >= 0)
                {
                    const double boundary = (double) sec * 4.0 * vandraBars (a.vandra);
                    const int at = juce::jlimit (0, n - 1, (int) std::lround ((boundary - ppq) / bps));
                    startChord (a, out, at, rootNow (a, end), lastVel, -1);
                }
                lastSection = sec;
            }
            else if (soundCount == 0 && a.sjalv && heldCount == 0)
                startChord (a, out, 0, rootNow (a, ppq), 0.8f, -1);
        }

        // 3) släpp stötar som är klara
        for (int i = 0; i < offCount;)
        {
            if (offs[i].when < clock + n)
            {
                const int at = (int) juce::jlimit<int64_t> (0, n - 1, offs[i].when - clock);
                noteOff (out, offs[i].note, at);
                offs[i] = offs[--offCount];
            }
            else ++i;
        }
        clock += n;
        publish();
    }

    // för panelen
    std::atomic<uint64_t> shownMask[2] {};
    std::atomic<int> stepNow { -1 };

private:
    int section (const AckordParams& a, double ppq) const
    {
        const int bars = vandraBars (a.vandra);
        return bars > 0 ? (int) std::floor (ppq / (4.0 * bars)) : 0;
    }
    int rootNow (const AckordParams& a, double ppq) const
    {
        const int base = heldCount > 0 ? held[heldCount - 1] : lastRoot;
        return base + (a.vandra > 0 && wasPlaying ? progression (section (a, ppq)) : 0);
    }

    void startChord (const AckordParams& a, juce::MidiBuffer& out, int at, int root, float vel, int64_t gate)
    {
        releaseAll (out, at);
        int iv[kMaxNotes];
        int cnt = intervals (a.typ, iv);
        if (a.sprid > 0.33f && cnt > 2) iv[1] += 12;                 // öppnare
        if (a.sprid > 0.66f && cnt < kMaxNotes) iv[cnt++] = -12;     // grund under
        if (a.liv > 0.0f && rnd() < a.liv * 0.5f) iv[0] += 12;       // en omvändning ibland
        for (int i = 0; i < cnt; ++i)
        {
            const int note = juce::jlimit (0, 127, root + iv[i]);
            float v = vel;
            if (a.liv > 0.0f) v *= 1.0f - a.liv * 0.25f * rnd();
            out.addEvent (juce::MidiMessage::noteOn (1, note, juce::jlimit (0.05f, 1.0f, v)), at);
            sounding[soundCount++] = note;
            noteMask[note >> 6] |= (uint64_t) 1 << (note & 63);
            if (gate > 0 && offCount < (int) std::size (offs)) offs[offCount++] = { clock + at + gate, note };
        }
    }
    void noteOff (juce::MidiBuffer& out, int note, int at)
    {
        for (int i = 0; i < soundCount; ++i)
            if (sounding[i] == note)
            {
                out.addEvent (juce::MidiMessage::noteOff (1, note), at);
                sounding[i] = sounding[--soundCount];
                noteMask[note >> 6] &= ~((uint64_t) 1 << (note & 63));
                return;
            }
    }
    void releaseAll (juce::MidiBuffer& out, int at)
    {
        for (int i = 0; i < soundCount; ++i) out.addEvent (juce::MidiMessage::noteOff (1, sounding[i]), at);
        soundCount = 0; offCount = 0;
        noteMask[0] = noteMask[1] = 0;
    }
    void addHeld (int k) { removeHeld (k); if (heldCount < (int) std::size (held)) held[heldCount++] = k; }
    void removeHeld (int k)
    {
        for (int i = 0; i < heldCount; ++i)
            if (held[i] == k) { for (int j = i; j < heldCount - 1; ++j) held[j] = held[j + 1]; --heldCount; return; }
    }
    float rnd() { seed = seed * 1664525u + 1013904223u; return (float) (seed >> 8) / 16777216.0f; }
    void publish() { shownMask[0].store (noteMask[0]); shownMask[1].store (noteMask[1]); }

    int held[16] {}; int heldCount = 0;
    int sounding[64] {}; int soundCount = 0;
    struct Off { int64_t when; int note; };
    Off offs[64] {}; int offCount = 0;
    int64_t clock = 0;
    int lastRoot = 57; float lastVel = 0.8f;
    int lastSection = -1;
    int64_t lastK = -1000000;
    bool wasPlaying = false;
    uint32_t seed = 0x7b1;
    uint64_t noteMask[2] {};
};
} // namespace tb
