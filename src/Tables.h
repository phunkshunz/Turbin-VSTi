#pragma once

// TURBIN – vågtabellerna. Alla 24 tabeller räknas fram matematiskt vid start
// (inget inbäddat ljud). Varje bildruta lagras i tio bandbegränsade nivåer
// (mipmaps), så att höga toner aldrig viker (aliasing).

#include <juce_dsp/juce_dsp.h>
#include "Dsp.h"
#include <memory>
#include <mutex>

namespace tb
{
using namespace mh;

constexpr int kFrames = 64;
constexpr int kLevels = 10;
constexpr int kBaseSize = 2048;      // nivå 0
constexpr int kMaxHarm = 512;        // nivå 0: 512 övertoner

inline int levelSize (int m) { return std::max (64, kBaseSize >> m); }
inline int levelHarm (int m) { return std::max (1, kMaxHarm >> m); }

struct Table
{
    const char* name = "";
    // data[frame][level] -> offset i pool
    std::vector<float> pool;
    int offset[kFrames][kLevels] {};
    const float* frame (int f, int level) const { return pool.data() + offset[f][level]; }
};

inline const char* tableName (int i)
{
    static const char* n[] = { "TURBIN", "SÅGBLAD", "PULS", "SINUSVIK", "FORMANT", "ORGEL", "SKRAMMEL", "SYNK",
                               "FM 2", "FM 3", "VASS", "GLAS", "BRUSKAM", "TRAPPA", "SPEKTRUM", "RÖST",
                               "STÅL", "OKTAV", "VÅGVIK", "HALVSINUS", "KAOS", "TRIANGELPULS", "SYRA", "MOLN" };
    return n[juce::jlimit (0, 23, i)];
}
constexpr int kNumTables = 24;

// ------------------------------------------------------------ bildrutor
// Varje funktion fyller en bildruta (kBaseSize sampel, en period) för position t (0..1).
// Antingen direkt i tid eller via övertoner (amp, fas).
struct Harmonics { float amp[kMaxHarm + 1] {}; float phase[kMaxHarm + 1] {}; };

// Returnerar true om bildrutan beskrivs av övertonerna i h, annars ligger den i out (tid).
// MSVC kraschar (C1001) när den optimerar den här stora funktionen. Den körs bara
// när tabellerna räknas fram vid start, så den får gå utan optimering på Windows.
#if defined (_MSC_VER)
 #pragma optimize ("", off)
#endif
inline bool genFrame (int table, float t, float* out, Harmonics& h, Rng& rng)
{
    bool harmonic = true;
    switch (table)
    {
        case 0: // TURBIN: övertonsserie där tyngdpunkten roterar uppåt, med en mjuk kam
        {
            const float centre = 1.0f + t * 48.0f;
            for (int k = 1; k <= kMaxHarm; ++k)
            {
                const float d = std::log2 ((float) k / centre);
                h.amp[k] = std::exp (-d * d * 1.6f) / std::sqrt ((float) k) + 0.25f / (float) k;
                h.amp[k] *= 0.6f + 0.4f * std::cos ((float) k * (0.5f + t * 2.0f));
            }
            break;
        }
        case 1: // SÅGBLAD: såg -> fyrkant genom att udda övertoner tar över
            for (int k = 1; k <= kMaxHarm; ++k) h.amp[k] = (k % 2 == 1 ? 1.0f : 1.0f - t) / (float) k;
            break;
        case 2: // PULS: pulsbredd 50 % -> 3 %
        {
            const float w = 0.5f - 0.47f * t;
            for (int k = 1; k <= kMaxHarm; ++k) { h.amp[k] = std::sin (kPi * k * w) / (float) k; h.phase[k] = kPi * 0.5f; }
            break;
        }
        case 3: // SINUSVIK: sinus som viks allt hårdare (i tid)
            harmonic = false;
            for (int i = 0; i < kBaseSize; ++i)
            {
                const float s = std::sin (kTwoPi * i / kBaseSize) * (1.0f + t * 7.0f);
                out[i] = std::sin (s * kPi * 0.5f);
            }
            break;
        case 4: // FORMANT: vokalerna a, e, i, o, u på en sågtand vid låg grundton
        case 15: // RÖST: samma men högre "röst" och mer andning
        {
            static const float F[5][3] = { { 800, 1150, 2900 }, { 400, 2000, 2550 }, { 290, 2250, 3000 }, { 450, 800, 2830 }, { 325, 700, 2530 } };
            const float pos = t * 4.0f; const int a = std::min (3, (int) pos); const float f = pos - a;
            const float base = table == 4 ? 70.0f : 140.0f;   // tänkt grundton
            for (int k = 1; k <= kMaxHarm; ++k)
            {
                const float hz = base * k;
                float g = 0.0f;
                for (int j = 0; j < 3; ++j)
                {
                    const float fc = lerpf (F[a][j], F[a + 1][j], f);
                    const float bw = 60.0f + fc * 0.08f;
                    g += (j == 0 ? 1.0f : j == 1 ? 0.6f : 0.35f) / (1.0f + ((hz - fc) / bw) * ((hz - fc) / bw));
                }
                h.amp[k] = g / std::sqrt ((float) k) * (hz < 9000.0f ? 1.0f : 0.0f);
                if (table == 15) h.phase[k] = rng.uni() * kTwoPi * 0.15f;
            }
            break;
        }
        case 5: // ORGEL: dragstänger som glider mellan registreringar
        {
            static const float reg[4][9] = { { 8, 8, 8, 0, 0, 0, 0, 0, 0 }, { 8, 6, 8, 4, 0, 3, 0, 0, 2 }, { 0, 0, 8, 8, 6, 4, 4, 2, 2 }, { 8, 0, 0, 8, 0, 8, 0, 0, 8 } };
            static const int harm[9] = { 1, 3, 2, 4, 6, 8, 10, 12, 16 };   // 16', 5 1/3', 8', 4' ...
            const float pos = t * 3.0f; const int a = std::min (2, (int) pos); const float f = pos - a;
            for (int d = 0; d < 9; ++d) h.amp[harm[d]] += lerpf (reg[a][d], reg[a + 1][d], f) / 8.0f;
            break;
        }
        case 6: // SKRAMMEL: metall – glesa övertoner med frödstyrda nivåer som byts ut
        {
            Rng r (77);
            for (int k = 1; k <= kMaxHarm; ++k)
            {
                const float a1 = r.uni(), a2 = r.uni();
                const bool on1 = r.uni() < 0.12f, on2 = r.uni() < 0.12f;
                h.amp[k] = lerpf (on1 ? a1 : 0.0f, on2 ? a2 : 0.0f, t) / std::pow ((float) k, 0.55f);
                h.phase[k] = r.uni() * kTwoPi;
            }
            h.amp[1] += 0.5f;
            break;
        }
        case 7: // SYNK: hård synk, slavkvot 1 -> 8 (i tid, bandbegränsas efteråt)
            harmonic = false;
            for (int i = 0; i < kBaseSize; ++i)
            {
                const float ratio = 1.0f + t * 7.0f;
                const float ph = std::fmod ((float) i / kBaseSize * ratio, 1.0f);
                out[i] = (2.0f * ph - 1.0f) * (1.0f - (float) i / kBaseSize * 0.3f);
            }
            break;
        case 8: // FM 2: bärare 1, modulator 2, index 0 -> 8
        case 9: // FM 3: bärare 1, modulator 3, index 0 -> 6
            harmonic = false;
            for (int i = 0; i < kBaseSize; ++i)
            {
                const float ph = kTwoPi * i / kBaseSize;
                const float idx = t * (table == 8 ? 8.0f : 6.0f);
                out[i] = std::sin (ph + idx * std::sin (ph * (table == 8 ? 2.0f : 3.0f)));
            }
            break;
        case 10: // VASS: udda övertoner, avrullningen öppnas
            for (int k = 1; k <= kMaxHarm; k += 2) h.amp[k] = std::pow ((float) k, -(2.2f - 1.4f * t));
            break;
        case 11: // GLAS: klockpartialer (heltal närmast klockans förhållanden)
        {
            static const int p[] = { 1, 2, 3, 4, 5, 7, 9, 11, 14, 17, 21, 26 };
            for (int j = 0; j < 12; ++j) h.amp[p[j]] = std::exp (-(float) j * (1.2f - t)) * (j % 3 == 1 ? 1.4f : 1.0f);
            break;
        }
        case 12: // BRUSKAM: band av brusiga övertoner (slumpfas) som sveper
        {
            Rng r (1234);
            const float centre = 4.0f + t * 120.0f;
            for (int k = 1; k <= kMaxHarm; ++k)
            {
                const float d = ((float) k - centre) / (6.0f + centre * 0.3f);
                h.amp[k] = (0.3f + 0.7f * r.uni()) * std::exp (-d * d) + 0.02f / (float) k;
                h.phase[k] = r.uni() * kTwoPi;
            }
            break;
        }
        case 13: // TRAPPA: kvantiserad såg, 64 -> 3 trappsteg
            harmonic = false;
            {
                const float steps = std::round (std::pow (2.0f, 6.0f - t * 4.4f));
                for (int i = 0; i < kBaseSize; ++i)
                {
                    const float ph = (float) i / kBaseSize;
                    out[i] = 2.0f * std::floor (ph * steps) / std::max (1.0f, steps - 1.0f) - 1.0f;
                }
            }
            break;
        case 14: // SPEKTRUM: kam av övertoner med luckor som vandrar
            for (int k = 1; k <= kMaxHarm; ++k)
            {
                const float gap = 0.5f + 0.5f * std::cos (kTwoPi * ((float) k / (3.0f + t * 9.0f)));
                h.amp[k] = gap / std::pow ((float) k, 0.85f);
            }
            break;
        case 16: // STÅL: såg genom resonant lågpass där brytfrekvensen stiger
        {
            const float fc = 2.0f + std::pow (t, 1.6f) * 200.0f;
            for (int k = 1; k <= kMaxHarm; ++k)
            {
                const float x = (float) k / fc;
                h.amp[k] = (1.0f / (float) k) / std::sqrt ((1.0f - x * x) * (1.0f - x * x) + (x / 6.0f) * (x / 6.0f) + 1.0e-3f) * 0.25f;
                h.amp[k] = std::min (h.amp[k], 2.0f);
            }
            break;
        }
        case 17: // OKTAV: sub, grundton och oktaver blandas in
            h.amp[1] = 1.0f; h.amp[2] = 0.6f * t; h.amp[4] = 0.4f * t * t; h.amp[8] = 0.25f * t * t * t;
            for (int k = 3; k <= 64; k += 2) h.amp[k] = (0.15f + 0.3f * t) / (float) (k * k);
            break;
        case 18: // VÅGVIK: triangel som viks
            harmonic = false;
            for (int i = 0; i < kBaseSize; ++i)
            {
                const float ph = (float) i / kBaseSize;
                float x = (4.0f * std::fabs (ph - 0.5f) - 1.0f) * (1.0f + t * 5.0f);
                while (x > 1.0f || x < -1.0f) x = x > 1.0f ? 2.0f - x : -2.0f - x;
                out[i] = x;
            }
            break;
        case 19: // HALVSINUS: sinus -> halvvågslikriktad -> smal puls
            harmonic = false;
            for (int i = 0; i < kBaseSize; ++i)
            {
                const float s = std::sin (kTwoPi * i / kBaseSize);
                const float hw = std::max (0.0f, s);
                out[i] = lerpf (s, std::pow (hw, 1.0f + t * 8.0f) * 2.0f - 0.6f, std::min (1.0f, t * 2.0f));
            }
            break;
        case 20: // KAOS: logistisk avbildning, ordning -> kaos (slätas och görs periodisk)
            harmonic = false;
            {
                const float rr = 3.5f + t * 0.49f;
                float x = 0.31f;
                std::vector<float> seq (64);
                for (int i = 0; i < 200; ++i) x = rr * x * (1.0f - x);
                for (auto& v : seq) { x = rr * x * (1.0f - x); v = x * 2.0f - 1.0f; }
                for (int i = 0; i < kBaseSize; ++i)
                {
                    const float p = (float) i / kBaseSize * 64.0f;
                    const int a = (int) p; const float f = p - a;
                    const float c = 0.5f - 0.5f * std::cos (f * kPi);
                    out[i] = lerpf (seq[(size_t) a], seq[(size_t) ((a + 1) % 64)], c);
                }
            }
            break;
        case 21: // TRIANGELPULS: triangel med variabel lutning -> såg
            harmonic = false;
            {
                const float k = 0.5f - 0.49f * t;
                for (int i = 0; i < kBaseSize; ++i)
                {
                    const float ph = (float) i / kBaseSize;
                    out[i] = ph < k ? -1.0f + 2.0f * ph / k : 1.0f - 2.0f * (ph - k) / (1.0f - k);
                }
            }
            break;
        case 22: // SYRA: såg -> fyrkant med resonanstopp som stiger (303-aktig)
        {
            const float res = 4.0f + t * 40.0f;
            for (int k = 1; k <= kMaxHarm; ++k)
            {
                const float base = (k % 2 == 1) ? 1.0f / (float) k : (1.0f - t) / (float) k;
                const float d = ((float) k - res) / (2.0f + res * 0.12f);
                h.amp[k] = base * (1.0f + 2.5f * std::exp (-d * d)) * (k < res * 2.5f ? 1.0f : 0.3f);
            }
            break;
        }
        case 23: // MOLN: mjuka additiva moln med långsamt skiftande faser
        default:
        {
            Rng r (999);
            for (int k = 1; k <= kMaxHarm; ++k)
            {
                const float base = r.uni();
                h.amp[k] = (k <= 48 ? (0.3f + 0.7f * std::fabs (std::sin (base * 6.0f + t * 3.0f))) / (float) k : 0.0f);
                h.phase[k] = (base + t * 0.5f * r.uni()) * kTwoPi;
            }
            break;
        }
    }
    return harmonic;
}
#if defined (_MSC_VER)
 #pragma optimize ("", on)
#endif

// ------------------------------------------------------------ banken
class TableBank
{
public:
    static std::shared_ptr<const TableBank> get()
    {
        static std::mutex m;
        static std::weak_ptr<const TableBank> cached;
        std::lock_guard<std::mutex> lock (m);
        if (auto s = cached.lock()) return s;
        auto b = std::make_shared<TableBank>();
        cached = b;
        return b;
    }

    TableBank()
    {
        juce::dsp::FFT fft (11);   // 2048
        std::vector<std::unique_ptr<juce::dsp::FFT>> inverse;
        for (int m = 0; m < kLevels; ++m) inverse.push_back (std::make_unique<juce::dsp::FFT> ((int) std::round (std::log2 ((double) levelSize (m)))));
        std::vector<float> buf (kBaseSize * 2), spec (kBaseSize * 2), lv;
        for (int t = 0; t < kNumTables; ++t)
        {
            auto& T = tables[(size_t) t];
            T.name = tableName (t);
            size_t total = 0;
            for (int m = 0; m < kLevels; ++m) total += (size_t) levelSize (m);
            T.pool.resize (total * kFrames);
            size_t off = 0;
            Rng rng (hash32 ((uint32_t) t + 1));
            for (int f = 0; f < kFrames; ++f)
            {
                const float pos = (float) f / (kFrames - 1);
                std::fill (buf.begin(), buf.end(), 0.0f);
                std::fill (spec.begin(), spec.end(), 0.0f);
                auto h = std::make_unique<Harmonics>();
                if (genFrame (t, pos, buf.data(), *h, rng))
                {
                    // övertoner direkt i spektrum: A sin(kx + φ) = A cos(kx + φ - π/2) -> bin = A N/2 e^{i(φ - π/2)}
                    for (int k = 1; k <= kMaxHarm; ++k)
                    {
                        const float a = h->amp[k] * (float) kBaseSize * 0.5f, ph = h->phase[k] - kPi * 0.5f;
                        spec[(size_t) (2 * k)] = a * std::cos (ph);
                        spec[(size_t) (2 * k + 1)] = a * std::sin (ph);
                    }
                }
                else
                {
                    std::copy (buf.begin(), buf.begin() + kBaseSize, spec.begin());
                    fft.performRealOnlyForwardTransform (spec.data());   // [re0, im0, re1, im1 ...]
                }
                for (int m = 0; m < kLevels; ++m)
                {
                    const int size = levelSize (m), H = levelHarm (m);
                    // bygg nivån: behåll övertoner 1..H, inverstransform i nivåns storlek
                    auto& inv = *inverse[(size_t) m];
                    lv.assign ((size_t) size * 2, 0.0f);
                    for (int k = 1; k <= H && k < size / 2; ++k)
                    {
                        lv[(size_t) (2 * k)] = spec[(size_t) (2 * k)];
                        lv[(size_t) (2 * k + 1)] = spec[(size_t) (2 * k + 1)];
                    }
                    inv.performRealOnlyInverseTransform (lv.data());
                    const float scale = (float) size / (float) kBaseSize;
                    T.offset[f][m] = (int) off;
                    for (int i = 0; i < size; ++i) T.pool[off + (size_t) i] = lv[(size_t) i] * scale;
                    off += (size_t) size;
                }
            }
            // gemensam normalisering per tabell (nivå 0, alla rutor), så att positionen inte ändrar volymen för mycket
            for (int f = 0; f < kFrames; ++f)
            {
                float pk = 1.0e-6f;
                const float* d = T.frame (f, 0);
                for (int i = 0; i < kBaseSize; ++i) pk = std::max (pk, std::fabs (d[i]));
                const float g = 0.9f / pk;
                for (int m = 0; m < kLevels; ++m)
                {
                    float* dm = T.pool.data() + T.offset[f][m];
                    for (int i = 0; i < levelSize (m); ++i) dm[i] *= g;
                }
            }
        }
    }

    const Table& table (int i) const { return tables[(size_t) juce::jlimit (0, kNumTables - 1, i)]; }

private:
    std::array<Table, kNumTables> tables;
};

// Läs en bildruta-blandning vid fas 0..1 med nivå vald efter frekvensen.
inline int levelFor (float hz, float sampleRate)
{
    const float maxH = (sampleRate * 0.45f) / std::max (1.0f, hz);
    int m = 0;
    while (m < kLevels - 1 && (float) levelHarm (m) > maxH) ++m;
    return m;
}

// Som levelFor, men med extra bandbredd (FM-sidband) som också måste rymmas under Nyquist.
inline int levelForBand (float hz, float extraHz, float sampleRate)
{
    const float room = std::max (sampleRate * 0.45f - extraHz, sampleRate * 0.02f);
    const float maxH = room / std::max (1.0f, hz);
    int m = 0;
    while (m < kLevels - 1 && (float) levelHarm (m) > maxH) ++m;
    return m;
}

// 4-punkts Hermite: renare topp och färre speglingar än linjär interpolation.
inline float hermite4 (const float* t, int i, int mask, float f)
{
    const float xm = t[(i - 1) & mask], x0 = t[i & mask], x1 = t[(i + 1) & mask], x2 = t[(i + 2) & mask];
    const float c1 = 0.5f * (x1 - xm), c2 = xm - 2.5f * x0 + 2.0f * x1 - 0.5f * x2, c3 = 0.5f * (x2 - xm) + 1.5f * (x0 - x1);
    return ((c3 * f + c2) * f + c1) * f + x0;
}
inline float readTable (const Table& T, float pos, int level, float phase)
{
    const float fp = clampf (pos, 0.0f, 1.0f) * (kFrames - 1);
    const int f0 = (int) fp; const int f1 = std::min (kFrames - 1, f0 + 1);
    const float ff = fp - (float) f0;
    const int size = levelSize (level);
    const float x = phase * (float) size;
    const int i0 = (int) x; const float fx = x - (float) i0;
    const int mask = size - 1;
    const float va = hermite4 (T.frame (f0, level), i0, mask, fx);
    if (ff < 1.0e-6f) return va;
    const float vb = hermite4 (T.frame (f1, level), i0, mask, fx);
    return va + (vb - va) * ff;
}
} // namespace tb
