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
enum AckRytm { RHall = 0, RStab, RDub, RPuls, REuklid, RTakt, RArp, kNumRytm };

inline juce::StringArray ackNames()    { return { "AV", "MOLL 7", "MOLL 9", "DUB", "MOLL 11", "SUS 2", "SUS 4", "KVINT", "DUR 7" }; }
inline juce::StringArray rytmNames()   { return { juce::String::fromUTF8 ("HÅLL"), "STAB", "DUB", "PULS", "EUKLID", "TAKT", "ARP" }; }
inline juce::StringArray vandraNames() { return { "AV", "1 TAKT", "2 TAKTER", "4 TAKTER", "8 TAKTER" }; }

struct AckordParams
{
    int typ = AckAv, rytm = RHall, vandra = 0;
    float sprid = 0.0f, liv = 0.0f;
    bool sjalv = false;
    float xyX = 0.5f, xyY = 0.5f;   // XY-plattan styr ARP: X = hur tätt och vilt, Y = hur högt och brett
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
            1,                                                               // TAKT: en gång per takt
            0xFFFF };                                                        // ARP: varje sextondel får chansen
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
        curN = n;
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
                    if (a.rytm == RArp) { arpStep (a, out, at, rootNow (a, k / 4.0), step, bps); continue; }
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
    // ARP: generativ arpeggiator. Spelar ackordets toner en i taget, sextondel för sextondel.
    // Den vandrar mest uppåt eller nedåt genom tonerna, hoppar ibland, upprepar ibland och tar
    // pauser. XY-plattan styr: X = hur tätt och vilt (fler toner, fler hopp, dubbelslag),
    // Y = hur högt och brett (fler oktaver). Ettan och trean i takten slår alltid och lite hårdare.
    void arpStep (const AckordParams& a, juce::MidiBuffer& out, int at, int root, int step, double bps)
    {
        const float x = juce::jlimit (0.0f, 1.0f, a.xyX), y = juce::jlimit (0.0f, 1.0f, a.xyY);
        const bool strong = (step & 7) == 0;
        if (! strong && rnd() > 0.35f + 0.6f * x) { releaseAll (out, at); return; }   // paus
        int iv[kMaxNotes];
        const int cnt = intervals (a.typ, iv);
        const int oct = 1 + juce::roundToInt (y * 2.0f);          // 1–3 oktaver
        const int total = cnt * oct;
        const float r = rnd();
        if (r < 0.12f + 0.25f * x)       arpPos += (rnd() < 0.5f ? -1 : 1) * (2 + (int) (rnd() * 3.0f));  // hopp
        else if (r < 0.2f + 0.25f * x)   {}                                                               // upprepa
        else                             arpPos += arpDir;                                                // vandra
        if (arpPos >= total) { arpPos = total - 2; arpDir = -1; }
        if (arpPos < 0)      { arpPos = std::min (1, total - 1); arpDir = 1; }
        if (strong && rnd() < 0.15f) arpDir = -arpDir;
        arpPos = juce::jlimit (0, std::max (0, total - 1), arpPos);
        const int note = juce::jlimit (0, 127, root + iv[arpPos % cnt] + 12 * (arpPos / cnt) + (a.sprid > 0.66f && arpPos == 0 ? -12 : 0));
        float v = (strong ? 0.95f : 0.7f + 0.2f * rnd()) * (1.0f - a.liv * 0.3f * rnd());
        releaseAll (out, at);
        const int64_t gate = (int64_t) ((0.12 + 0.1 * (1.0 - x)) / bps);
        playOne (out, at, note, v, gate);
        const int at2 = at + (int) (0.125 / bps);
        if (x > 0.6f && at2 < curN && rnd() < (x - 0.6f) * 0.9f)        // dubbelslag på trettiotvåendel
            playOne (out, at2, note, v * 0.75f, (int64_t) (0.08 / bps));
    }
    void playOne (juce::MidiBuffer& out, int at, int note, float v, int64_t gate)
    {
        out.addEvent (juce::MidiMessage::noteOn (1, note, juce::jlimit (0.05f, 1.0f, v)), at);
        if (soundCount < (int) std::size (sounding)) sounding[soundCount++] = note;
        noteMask[note >> 6] |= (uint64_t) 1 << (note & 63);
        if (gate > 0 && offCount < (int) std::size (offs)) offs[offCount++] = { clock + at + gate, note };
    }
    int arpPos = 0, arpDir = 1, curN = 1;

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

// ------------------------------------------------------------ XY-PLATTAN
// En punkt på en platta flyttar alla 8 makron på en gång. X går från lugnt till kaos (makrona
// går mest uppåt), Y blandar: en del makron upp, andra ner. Varje frö ger egna riktningar.
// Punkten i mitten = ljudet exakt som presetet. Punkten glider mjukt, så inget hackar.
struct XyPlatta
{
    float x = 0.5f, y = 0.5f;
    float dx[kMacros] {}, dy[kMacros] {};
    int lastSeed = -1;

    void build (int seed)
    {
        uint32_t s = (uint32_t) seed * 2654435761u + 12345u;
        auto r = [&] { s = s * 1664525u + 1013904223u; return (float) (s >> 8) / 16777216.0f; };
        for (int m = 0; m < kMacros; ++m)
        {
            dx[m] = 0.35f + 0.65f * r();                // lugnt → kaos: nästan alla uppåt
            if (r() < 0.2f) dx[m] = -0.5f * dx[m];     // någon enstaka åt andra hållet
            dy[m] = 2.0f * r() - 1.0f;                 // Y: blandat upp och ner
        }
        lastSeed = seed;
    }
    void apply (Params& P, float tx, float ty, float djup, int seed, int n, double sr)
    {
        if (seed != lastSeed) build (seed);
        const float a = 1.0f - std::exp (-(float) n / (0.03f * (float) sr));   // ~30 ms glid
        x += (tx - x) * a; y += (ty - y) * a;
        const float ox = (x - 0.5f) * 2.0f, oy = (y - 0.5f) * 2.0f;
        if (std::abs (ox) < 1.0e-4f && std::abs (oy) < 1.0e-4f) return;
        for (int m = 0; m < kMacros; ++m)
            P.macro[m] = juce::jlimit (0.0f, 1.0f, P.macro[m] + djup * 0.6f * (dx[m] * ox + dy[m] * oy));
    }
};

// ------------------------------------------------------------ HALLEN
// Ett rum som är stämt efter ackordet: sex kamfilter ringer på ackordets toner (vikta till
// ett mellanregister), följt av lite diffusion. Svansen hamnar alltid i tonart.
// mix 0 = orört (ingenting räknas).
class Hallen
{
public:
    void prepare (double sampleRate)
    {
        sr = (float) sampleRate;
        const int maxLen = (int) (sr / 40.0f) + 4;
        for (auto& c : combs) { c.buf.assign ((size_t) maxLen, 0.0f); c.w = 0; c.lp = 0; c.len = c.target = sr / 220.0f; }
        static const float apMs[4] = { 5.3f, 7.9f, 6.1f, 9.7f };
        for (int i = 0; i < 4; ++i) { ap[i].buf.assign ((size_t) (apMs[i] * 0.001f * sr) + 1, 0.0f); ap[i].w = 0; }
        hp = 0; mixNow = 0;
        setNotes ({ 57, 60, 64 });
    }

    // ackordets toner (MIDI). Tom lista = behåll det förra ackordet.
    void setNotes (std::initializer_list<int> notes) { std::vector<int> v (notes); setNotes (v); }
    void setNotes (const std::vector<int>& notes)
    {
        if (notes.empty()) return;
        for (int i = 0; i < kCombs; ++i)
        {
            const int k = (int) notes.size();
            float f = 440.0f * std::exp2 (((float) notes[(size_t) (i % k)] - 69.0f) / 12.0f);
            if (i >= k) f *= (i / k) % 2 == 1 ? 2.0f : 0.5f;   // fler kammar än toner: oktaver
            while (f < 90.0f)  f *= 2.0f;
            while (f > 360.0f) f *= 0.5f;
            combs[(size_t) i].target = sr / f;
        }
    }

    // mix 0..1, tid 0..1 (0,4 .. 8 s), ljus 0..1
    void process (float* L, float* R, int n, float mix, float tid, float ljus)
    {
        if (mix <= 0.0f && mixNow < 1.0e-5f) { mixNow = 0; return; }
        const float t60 = 0.4f + 7.6f * tid * tid;
        const float lpK = 1.0f - std::exp (-6.2831853f * (1500.0f + 10500.0f * ljus * ljus) / sr);
        const float hpK = 1.0f - std::exp (-6.2831853f * 120.0f / sr);
        const float glideK = 1.0f - std::exp (-1.0f / (0.03f * sr));
        const float mixK = 1.0f - std::exp (-1.0f / (0.03f * sr));
        for (int i = 0; i < n; ++i)
        {
            mixNow += (mix - mixNow) * mixK;
            float x = 0.5f * (L[i] + R[i]);
            hp += (x - hp) * hpK;
            x = (x - hp) * 0.16f;
            float wl = 0, wr = 0;
            for (int c = 0; c < kCombs; ++c)
            {
                auto& cb = combs[(size_t) c];
                cb.len += (cb.target - cb.len) * glideK;
                const int size = (int) cb.buf.size();
                float rp = (float) cb.w - cb.len;
                while (rp < 0) rp += (float) size;
                const int i0 = (int) rp; const float fr = rp - (float) i0;
                const float y = cb.buf[(size_t) i0] + fr * (cb.buf[(size_t) ((i0 + 1) % size)] - cb.buf[(size_t) i0]);
                const float g = std::pow (10.0f, -3.0f * cb.len / (t60 * sr));
                cb.lp += (y - cb.lp) * lpK;
                cb.buf[(size_t) cb.w] = x + g * cb.lp;
                cb.w = (cb.w + 1) % size;
                (c & 1 ? wr : wl) += y;
            }
            wl = allpass (ap[0], allpass (ap[1], wl));
            wr = allpass (ap[2], allpass (ap[3], wr));
            // torrt lite ner när hallen fylls, så att summan håller nivån
            const float dry = 1.0f - 0.25f * mixNow, wet = 0.5f * mixNow;
            L[i] = L[i] * dry + std::tanh (wl * 0.8f) * wet;
            R[i] = R[i] * dry + std::tanh (wr * 0.8f) * wet;
        }
    }

private:
    static constexpr int kCombs = 6;
    struct Comb { std::vector<float> buf; int w = 0; float len = 200, target = 200, lp = 0; };
    struct Ap { std::vector<float> buf; int w = 0; };
    static float allpass (Ap& a, float x)
    {
        const float d = a.buf[(size_t) a.w];
        const float y = d - 0.6f * x;
        a.buf[(size_t) a.w] = x + 0.6f * y;
        a.w = (a.w + 1) % (int) a.buf.size();
        return y;
    }
    std::array<Comb, kCombs> combs;
    Ap ap[4];
    float sr = 48000.0f, hp = 0, mixNow = 0;
};

// ------------------------------------------------------------ NÖDSTOPP och ÖVERVARV
// NÖDSTOPP: turbinen tappar varvet. Ljudet saktar in och sjunker tills det står still
// (som ett band som stannar). Släpp knappen: den varvar upp igen och glider in i takten.
// ÖVERVARV: tonen skriker uppåt och VARVTAL går i botten så länge knappen hålls.
// Inget nedtryckt = orört.
inline juce::StringArray nodTidNames() { return { "1/4", "1/2", "1 SLAG", "2 SLAG", "1 TAKT", "2 TAKTER" }; }
inline double nodTidBeats (int i) { static const double b[] = { 0.25, 0.5, 1.0, 2.0, 4.0, 8.0 }; return b[juce::jlimit (0, 5, i)]; }

class Nodstopp
{
public:
    enum State { Idle, Stopping, Stopped, SpinUp, Catch };

    void prepare (double sampleRate)
    {
        sr = (float) sampleRate;
        const int len = (int) (sr * 8.0f);
        for (auto& b : tape) b.assign ((size_t) len, 0.0f);
        w = 0; state = Idle; rate = 1; rp = 0; xf = 0;
    }
    State now() const { return state; }
    float rateNow() const { return state == Idle ? 1.0f : rate; }

    // hold = knappen nedtryckt, sec = hur lång tid stoppet tar
    void process (float* L, float* R, int n, bool hold, float sec)
    {
        const int size = (int) tape[0].size();
        if (hold && (state == Idle || state == SpinUp || state == Catch))
        {
            if (state == Idle) rp = (double) w;   // läshuvudet börjar där vi är
            state = Stopping;
        }
        if (! hold && (state == Stopping || state == Stopped)) state = SpinUp;
        const float stepDown = 1.0f / std::max (1.0f, sec * sr);
        const float stepUp = 1.0f / std::max (1.0f, 0.6f * sec * sr);
        const float xfStep = 1.0f / (0.025f * sr);
        for (int i = 0; i < n; ++i)
        {
            const float inL = L[i], inR = R[i];
            if (state == Idle || state == Stopping)
            {
                tape[0][(size_t) w] = inL; tape[1][(size_t) w] = inR;
                w = (w + 1) % size;
            }
            if (state == Idle) continue;

            if (state == Stopping) { rate = std::max (0.0f, rate - stepDown); if (rate <= 0) state = Stopped; }
            else if (state == SpinUp) { rate = std::min (1.0f, rate + stepUp); if (rate >= 1) { state = Catch; xf = 0; } }

            // bandet: läs med farten (kvadratisk kurva låter som en motor som tappar)
            const float sp = rate * rate;
            const int i0 = (int) rp; const float fr = (float) (rp - i0);
            const int i1 = (i0 + 1) % size;
            float tl = tape[0][(size_t) i0] + fr * (tape[0][(size_t) i1] - tape[0][(size_t) i0]);
            float tr = tape[1][(size_t) i0] + fr * (tape[1][(size_t) i1] - tape[1][(size_t) i0]);
            rp += sp; if (rp >= size) rp -= size;
            const float g = std::min (1.0f, rate * 5.0f);
            tl *= g; tr *= g;
            if (state == Catch)
            {
                xf = std::min (1.0f, xf + xfStep);
                tl = tl * (1.0f - xf) + inL * xf; tr = tr * (1.0f - xf) + inR * xf;
                if (xf >= 1.0f) { state = Idle; rate = 1; }
            }
            L[i] = tl; R[i] = tr;
        }
    }

private:
    std::vector<float> tape[2];
    int w = 0;
    double rp = 0;
    float sr = 48000.0f, rate = 1, xf = 0;
    State state = Idle;
};

struct Overvarv
{
    float ton = 0;   // halvtoner uppåt just nu
    void tick (bool hold, float sec, int n, double sr)
    {
        const float target = hold ? 12.0f : 0.0f;
        const float tau = std::max (0.01f, (hold ? 0.45f : 0.25f) * sec);
        ton += (target - ton) * (1.0f - std::exp (-(float) n / ((float) sr * tau)));
        if (! hold && ton < 0.01f) ton = 0;
    }
};
} // namespace tb
